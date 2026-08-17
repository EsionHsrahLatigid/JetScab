# Research Mapping

JetScab is a short modulated-delay flanger. Its core identity is delayed dry
reference cancellation, dual fractional wet heads, and bounded feedback rather
than allpass phasing or chorus-only widening.

## Sources

- Julius O. Smith, PASP, "Flanging": supports the short delay, moving comb, and
  LFO-modulated read position basis for flanging.
- Julius O. Smith, PASP, "Fractional Delay Filtering" and "Delay Line
  Interpolation": support fractional read positions and interpolation for
  smoothly moving delay heads.
- William M. Hartmann, AES Journal record on flanging/phasing perception:
  supports keeping JetScab delay-line based and distinct from PhaseCoffin's
  allpass phaser design.
- JUCE 8.0.15 project evidence: supports APVTS state, custom editor,
  deterministic tests, and staged VST3/Standalone/AU products.

## Implementation Interpretation

Through-zero flanging is approximated by delaying the dry reference inside the
plug-in and sweeping wet fractional read heads around that delayed reference.
This creates predictable cancellation/addition points without negative host
latency. The plug-in reports the delayed dry reference as processor latency after
`prepareToPlay`.

The dual-head design uses two bounded fractional reads with a continuous
crossfade, so head handoff is controlled instead of an abrupt read jump. Feedback
is polarity-aware and capped below unity before a final soft finite guard.

## Safety Invariants

- Delay memory is allocated and cleared in `prepare`/`reset`, not during steady
  state processing.
- Audio processing performs no locks, logging, file I/O, network I/O, or heap
  growth.
- Fractional read positions are clamped inside initialized delay memory.
- Feedback maps below unity and is soft-limited before writing back.
- Parameters and input samples sanitize non-finite values.
- Final output is finite and bounded.

## Limits

JetScab is intentionally harsh and metallic, but it is not a physical tape-flange
emulation. The scab jitter control is deterministic digital abrasion, not random
analog wow/flutter.
