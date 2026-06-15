#include "PluginProcessor.h"
#include "PluginEditor.h"


static std::unique_ptr<juce::AudioParameterFloat> createFloatParameter (
    const juce::String& id,
    const juce::String& name,
    juce::NormalisableRange<float> range,
    float defaultValue,
    const juce::String& label)
{
    return std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID (id, 1), name, range, defaultValue,
        juce::AudioParameterFloatAttributes().withLabel (label));
}

juce::AudioProcessorValueTreeState::ParameterLayout QuantizerbitcrusherAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (createFloatParameter ("drive", "Input Drive", juce::NormalisableRange<float> (0.0f, 24.0f, 0.1f), 0.0f, "dB"));
    layout.add (createFloatParameter ("bits", "Bit Depth", juce::NormalisableRange<float> (2.0f, 24.0f, 0.1f), 24.0f, "bits"));
    layout.add (createFloatParameter ("downsample", "Downsample", juce::NormalisableRange<float> (1.0f, 50.0f, 0.1f), 1.0f, "x"));

    // skew, altrimenti i primi 200 Hz si mangiano mezza corsa del knob
    layout.add (createFloatParameter ("cutoff", "Filter Cutoff", juce::NormalisableRange<float> (20.0f, 20000.0f, 1.0f, 0.3f), 20000.0f, "Hz"));

    layout.add (createFloatParameter ("mix", "Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f, "%"));
    layout.add (createFloatParameter ("output", "Output Level", juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, "dB"));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID ("bypass", 1), "Bypass", false));

    return layout;
}

QuantizerbitcrusherAudioProcessor::QuantizerbitcrusherAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       apvts (*this, nullptr, "Parameters", createParameterLayout())
#else
     : apvts (*this, nullptr, "Parameters", createParameterLayout())
#endif
{
}

QuantizerbitcrusherAudioProcessor::~QuantizerbitcrusherAudioProcessor() {}

const juce::String QuantizerbitcrusherAudioProcessor::getName() const { return JucePlugin_Name; }

bool QuantizerbitcrusherAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool QuantizerbitcrusherAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool QuantizerbitcrusherAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double QuantizerbitcrusherAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int    QuantizerbitcrusherAudioProcessor::getNumPrograms()              { return 1; } // 0 fa crashare qualche host
int    QuantizerbitcrusherAudioProcessor::getCurrentProgram()           { return 0; }
void   QuantizerbitcrusherAudioProcessor::setCurrentProgram (int)       {}
const  juce::String QuantizerbitcrusherAudioProcessor::getProgramName (int) { return {}; }
void   QuantizerbitcrusherAudioProcessor::changeProgramName (int, const juce::String&) {}

void QuantizerbitcrusherAudioProcessor::prepareToPlay (double, int)
{
    auto n = getTotalNumInputChannels();
    downsamplePhase.assign (n, 0.0f);
    heldSample.assign      (n, 0.0f);
    filterState.assign     (n, 0.0f);
}

void QuantizerbitcrusherAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool QuantizerbitcrusherAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

// tanh puro schiacciava tutto e il crush non si sentiva piu.
// cosi sotto knee passa dritto e satura solo quello che esce.
static inline float driveSaturate (float x) noexcept
{
    constexpr float knee = 0.8f;
    const float a = std::abs (x);
    if (a <= knee) return x;
    const float sign = (x < 0.0f) ? -1.0f : 1.0f;
    const float over = (a - knee) / (1.0f - knee);
    return sign * (knee + (1.0f - knee) * std::tanh (over));
}

void QuantizerbitcrusherAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    auto driveDb    = apvts.getRawParameterValue ("drive")->load();
    auto bits       = apvts.getRawParameterValue ("bits")->load();
    auto downsample = apvts.getRawParameterValue ("downsample")->load();
    auto cutoffHz   = apvts.getRawParameterValue ("cutoff")->load();
    auto mixPct     = apvts.getRawParameterValue ("mix")->load();
    auto outputDb   = apvts.getRawParameterValue ("output")->load();
    auto bypass     = apvts.getRawParameterValue ("bypass")->load() > 0.5f;

    // TODO: questi andrebbero smoothati, girando mix o output di scatto si sente lo zipper
    auto driveGain  = juce::Decibels::decibelsToGain (driveDb);
    auto outputGain = juce::Decibels::decibelsToGain (outputDb);
    auto mix        = mixPct / 100.0f;

    float halfLevels = std::pow (2.0f, bits - 1.0f); // -1 perche il segnale e bipolare

    auto sampleRate = getSampleRate();
    float alpha = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * cutoffHz / (float) sampleRate);

    float blockMaxPeak = 0.0f;

    for (int channel = 0; channel < totalNumInputChannels; ++channel)
    {
        auto* channelData = buffer.getWritePointer (channel);

        if (channel >= (int) downsamplePhase.size())
            continue;

        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            float inSample = channelData[sample];

            if (bypass)
            {
                channelData[sample] = inSample;
                blockMaxPeak = std::max (blockMaxPeak, std::abs (inSample));
                continue;
            }

            float x = driveSaturate (inSample * driveGain);

            downsamplePhase[channel] += 1.0f;
            while (downsamplePhase[channel] >= downsample) // while e non if: se giri il knob di colpo la fase resta indietro
            {
                downsamplePhase[channel] -= downsample;
                heldSample[channel] = x;
            }
            x = heldSample[channel];

            // sopra i 23 bit il round non fa niente di utile e si sente solo lo sporco del float
            if (bits < 23.5f)
                x = std::round (x * halfLevels) / halfLevels;

            filterState[channel] = filterState[channel] + alpha * (x - filterState[channel]);
            x = filterState[channel];

            channelData[sample] = (inSample + (x - inSample) * mix) * outputGain;
            blockMaxPeak = std::max (blockMaxPeak, std::abs (channelData[sample]));
        }
    }

    // attacco istantaneo, rilascio lento. 0.82 provato a orecchio col timer a 30 Hz
    float currentPeak = outputLevel.load();
    outputLevel.store (blockMaxPeak > currentPeak
                       ? blockMaxPeak
                       : currentPeak * 0.82f + blockMaxPeak * 0.18f);
}

bool QuantizerbitcrusherAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* QuantizerbitcrusherAudioProcessor::createEditor()
{
    return new QuantizerbitcrusherAudioProcessorEditor (*this);
}

void QuantizerbitcrusherAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void QuantizerbitcrusherAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new QuantizerbitcrusherAudioProcessor();
}
