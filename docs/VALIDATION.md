# Validation record

Keep host simulation, console service responses and actual game behavior separate.

## Private repository preparation

The renamed checkout compiled with LLVM and PS5 payload SDK 0.43 on Windows.
Its host core compiled with GCC and all 18 C-engine tests passed. The renamed
ELF has not been installed or run on a PS5. Host CI has no console access and
does not publish binaries. The earlier browser results below are not repeated
or claimed for this renamed checkout.

## Recorded prototype checks — 6 December 2026

- 18 tests exercised the actual compiled C transition engine on Windows: round
  trip, busy game refusal, duplicate clicks/managers, unknown state, remaining
  mounts, timeouts, delayed launch and unexpected process changes.
- An isolated headless PC browser exercised the earlier selector's images,
  delay controls, accepted-choice close state and reopening. This was not a PS5
  controller navigation test. The renamed copy in this repository needs its own
  browser check.
- Earlier console build 0.1.0, firmware 13.20: idle transitions
  Kraken → ShadowMount Plus (6.11 s), ShadowMount Plus → Kraken (7.11 s),
  Kraken → ShadowMount Plus (6.12 s). These timings include the configured delay.
  Process/API disappearance was observed before the next manager's launch.
- Console build 0.1.1: the combined icon was read back and matched its local
  SHA-256. ShadowMount remained active; no new game or switching test was run
  for that visual update.

The original private logs are deliberately not included. They contain machine-
specific information and do not certify another build. Renaming and packaging
this repository does not turn the earlier checks into new console validation.

## Not yet established

- Reliable game launch, play, exit and subsequent handover in both directions.
- Cleanup for all active USB image formats, kernel hooks and title metadata.
- Controller navigation and tile behavior across cold boot, rest and wake.
- Recovery after a crash, interrupted operation, changed firmware or newer API.
- General firmware compatibility or safety for consoles other than the recorded setup.

See TESTING.md for the pending manual checks. This is experimental code, not a
claim of a supported upstream lifecycle contract.
