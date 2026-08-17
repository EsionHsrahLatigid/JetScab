# Design

JetScab uses the simple monochrome 8-bit EHL interface contract through
`juce-ehl-design-module`: flat four-level palette only (`#050505`, `#2A2A2A`,
`#8A8A86`, `#F2F2F0`), 4 px base grid / 8 px major spacing, shared product
header, one shared divider, a V2 `ParameterDisplay` field, and shared labelled
control cells below that display. The display is a quantized view of current
parameter state polled from the visible controls at 30 Hz; it is not an audio
meter, waveform monitor, fake visualizer, or audio-thread signal view. The
editor default size is 640 x 360 and the minimum is 512 x 320.
`GenericAudioProcessorEditor` is not used.

The interface exposes every host parameter as a bound control with a stable
component ID, accessible name, keyboard focus, and tooltip. `ParameterDisplay`
is visible and noninteractive, with `DisplayKind::flanger` matching the plug-in
class. DSP, parameter IDs, bundle ID, and accessibility contracts are unchanged.

The DSP is a through-zero-style flanger:

- delayed dry reference around 9.5 ms;
- dual short fractional wet heads;
- smoothed LFO/manual/depth controls;
- deterministic stepped scab jitter;
- polarity-aware bounded regeneration;
- stereo phase spread;
- final finite soft guard.

The audio callback and direct DSP callees avoid allocation, locks, logging,
filesystem/network access, exceptions, and unbounded history scans. Delay-line
storage is preallocated during `prepare`. `processBlock` calls the DSP in
sample-frame order through `processFrame`, so stereo channels share the current
LFO phase and advance modulation exactly once per frame.
