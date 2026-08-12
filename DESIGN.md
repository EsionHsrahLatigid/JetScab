# Design

JetScab keeps the strict DHN9 simple monochrome 8-bit contract: flat four-level
palette only (`#050505`, `#2A2A2A`, `#8A8A86`, `#F2F2F0`), 4 px base grid / 8 px
major spacing, product name at `y=16`, compact function label at `y=48`, one
1 px divider at `y=72`, and controls starting at absolute `y=80`. There is no
full-canvas grid, tagline, package ID, decorative motif,
fake visualizer, meter, panel, outer frame, or parameter-driven atmospheric
paint. The editor default size remains 960 x 544 and the minimum remains 720 x
432. `GenericAudioProcessorEditor` is not used.

The interface exposes every host parameter as a bound control with a stable
component ID, accessible name, keyboard focus, and tooltip. DSP, parameter IDs,
bundle ID, and accessibility contracts are unchanged.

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
