# JetScab

JetScab is an EHL Digital Harsh Noise flanger for JUCE. It uses a short
fractional delay line with two moving read heads, a delayed dry reference, and
bounded polarity-aware feedback to create aggressive jet and metal-comb motion.

The processor is "through-zero-style": the dry path is delayed internally so the
wet heads can sweep around the delayed reference and produce the cancellation
behavior associated with through-zero flanging. It does not advertise negative
host latency or a physically impossible pre-echo.

## Identity

- Product: `JetScab`
- Repository slug: `jetscab`
- Bundle ID: `jp.ehl.jetscab`
- Manufacturer: `EsionHsrahLatigid`
- Manufacturer code: `EHL_`
- Plugin code: `JtSb`

## Controls

- `baseDelay` / Base Delay: shifts the flange center.
- `depth` / Depth: sets sweep width around the apparent zero point.
- `rate` / Rate: controls deterministic LFO speed.
- `manual` / Manual: offsets the sweep for fixed comb positions.
- `regen` / Regen: feeds the wet head back below unity.
- `polarity` / Feedback Polarity: flips additive/cancelling feedback sign.
- `headOffset` / Head Offset: separates the dual fractional heads.
- `scabJitter` / Scab Jitter: adds deterministic stepped sweep abrasion.
- `stereoSpread` / Stereo Spread: offsets left/right head phases.
- `mix` / Mix: blends delayed dry and processed flange.
- `output` / Output: trims the bounded final stage.

## Build

```sh
cmake --preset engine-debug
cmake --build --preset engine-debug
ctest --preset engine-debug --output-on-failure

cmake --preset plugin-release -DEHL_JUCE_SOURCE_DIR=/path/to/JUCE
cmake --build --preset plugin-release
ctest --preset plugin-release --output-on-failure
```

The project pins JUCE to `91ad83ae34a81e0833b1a2b0866f54846370ae53` when
network FetchContent is used. Set `EHL_JUCE_SOURCE_DIR` for offline builds.

On local macOS builds, VST3 and AU products are copied after build to the current
user's standard Audio Plug-Ins folders. CI and non-macOS builds leave this off
by default. Override with `-DEHL_COPY_PLUGIN_AFTER_BUILD=ON|OFF`; Standalone
products are only staged under the artifact tree.

Stable artifacts:

```text
artifacts/plugin-release/macos-arm64/standalone/jetscab_standalone_plugin.app
artifacts/plugin-release/macos-arm64/vst3/jetscab_vst3_plugin.vst3
artifacts/plugin-release/macos-arm64/au/jetscab_au_plugin.component
artifacts/plugin-release/macos-arm64/ARTIFACTS.txt

artifacts/plugin-release/windows-x64/standalone/jetscab_standalone_plugin.exe
artifacts/plugin-release/windows-x64/vst3/jetscab_vst3_plugin.vst3
artifacts/plugin-release/windows-x64/ARTIFACTS.txt
```

## Tests

- `jetscab_dsp_tests`: timing, cancellation, handoff, feedback stability,
  stereo divergence, reset/determinism, silence, mono/stereo, and non-finite
  handling.
- `jetscab_plugin_tests`: metadata, parameter IDs/names, state round-trip,
  delayed dry latency declaration, finite processing, and bus layout contracts.
- `jetscab_editor_tests`: custom monochrome editor, parameter controls,
  accessible names, component IDs, tooltips, focus, minimal header-only paint,
  strict palette use, and the shared EHL module header/divider/plain-body contract.
- `jetscab_artifact_contract`: staged product directory layout.

Digital limiting in this plug-in is only a finite-output guard. It is not an SPL,
hearing-safety, or loudness-compliance guarantee.
