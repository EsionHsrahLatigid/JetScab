# Design

JetScab keeps the shared DHN9 monochrome 8-bit system: 8 px grid, grayscale
palette, procedural pixel motif, no external images, no external fonts, default
960 x 544 editor, and minimum 720 x 432 editor. `GenericAudioProcessorEditor`
is not used.

The interface exposes every host parameter as a bound slider with a stable
component ID, accessible name, keyboard focus, and tooltip. The motif visualizes
comb teeth and sweep intensity from the live depth/manual/mix values.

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
