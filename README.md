# Quantizer — Bitcrusher

Lo-fi bitcrusher made with JUCE 8. Builds as VST3, AU and Standalone.

![screenshot](assets/screenshot.png)

## How it works

Chain is: input -> pre-drive -> downsample (sample & hold) -> quantize -> LP filter -> mix -> output.

The drive sits before the quantizer on purpose. It only saturates above a knee instead of
squashing everything, so the signal hits the quantizer high enough that the crush is actually
audible instead of just eating the loud parts.

Params:

- **Drive** 0-24 dB, saturation before the crush
- **Bit Depth** 2-24 bit
- **Downsample** 1-50x — sample & hold, not real resampling
- **LP Filter** 20 Hz to 20 kHz, one pole, after the crush
- **Mix** dry/wet
- **Output** -24/+12 dB

## Building

Needs [JUCE 8](https://juce.com) and Xcode.

Open the `.jucer` in Projucer, fix the local JUCE path (this regenerates `Builds/` and
`JuceLibraryCode/`), then open the Xcode project in `Builds/MacOSX/` and build whichever
target you need.

## Known issues

No parameter smoothing yet, so twisting the knobs fast during playback zippers.
