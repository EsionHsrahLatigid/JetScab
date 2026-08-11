# Build Notes

Requirements: CMake 3.22+, C++17 compiler, and JUCE `91ad83ae34a81e0833b1a2b0866f54846370ae53`.

`engine-debug` builds only the JUCE-independent DSP tests. `plugin-release` builds VST3 and Standalone on every platform and AU on Apple, then stages products through `ehl_stage_products`.

JetScab declares the internal delayed dry reference as plug-in latency after `prepareToPlay`. Host builds should run the plugin tests as well as the DSP tests when changing the flanger timing.
