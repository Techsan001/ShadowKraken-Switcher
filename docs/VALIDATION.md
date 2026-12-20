# Validation

## Current 0.1.8 — 20 December 2026

- ELF size: **1,715,240 bytes**.
- SHA-256: `4103b96806cbb3bed8e5dd8ecb202fe3df4a4f7c678b2f361a40aa5b519e0a1b`.
- Built with LLVM and PS5 payload SDK v0.43. The 53 compiled-core, resolver and
  localisation tests passed on the PC.
- Isolated browser fixtures passed the idle handover, close confirmation and
  all 24 interface locales, including Arabic RTL.
- Console setup: PS5 firmware 13.20, ShadowMount Plus 1.7beta12, Kraken Mount
  0.6.0 and Payload Manager 0.6.6. Both installed ELF copies were read back
  and matched the release hash. The running controller reported 0.1.8.
- The maintainer confirmed that both keep actions worked. Controller logs showed
  each requested stop. Process checks showed ShadowMount Plus still running
  after keeping it, then only Kraken Mount running after keeping Kraken Mount.
- The Kraken log shows its waiting instance continued startup after
  ShadowMount Plus exited. The Kraken PID was sampled after that action.

## Historical 0.1.6 — 6 December 2026

- ELF size: **1,698,544 bytes**.
- SHA-256: `d823e719290f3a8a3ad109b13d3f2281fda41d243f8fe2d23cce195f7034d7c2`.
- Built with LLVM and free PS5 payload SDK v0.43, warnings treated as errors.
- 45 compiled-core/resolver/localisation tests passed, including all 31 console
  language codes, metadata fallback and bounded translated notifications.
- Browser fixtures passed all 24 catalogues, Arabic RTL, version visibility,
  confirmation/cancel protections and 1280 × 720 layout. Separate close-dialog
  and real idle-simulator fixtures passed; icons loaded and reopening worked.
- Installed at idle on the same PS5 setup documented below. The API reported
  version 0.1.6 and system language `fr`. The remote ELF was read back and hashed;
  served HTML, JS and locale assets matched the embedded source.
- The existing Kraken process, six observed mounts, 3-second delay and Payload
  Manager configuration were preserved. No game was opened/closed and no mounter
  was switched by this deployment. The old 0.1.5 ELF was backed up.
- French detection is a console API observation. Other languages were browser
  fixtures; console languages were not changed and there was no native-speaker
  review of all translations. Game handover trials below belong to 0.1.4/0.1.5.

## Historical first public baseline 0.1.5

Recorded on **6 December 2026**. PC fixtures, console observations and user game
tests are distinguished below. Private raw logs and machine addresses are not included.

## Exact distributed binary

The public checkout rebuilds the exact bytes installed for the real 0.1.5 trial.

- Version: **0.1.5**.
- ELF size: **1,452,080 bytes**.
- SHA-256: `b0648a0f1a2d6f60d732afa47d1de74d82cee786f4186339531aab37ad26fc4b`.
- LLVM + free PS5 payload SDK v0.43; warnings treated as errors.
- The tested short UI/tile name **ShadowKraken** is retained to keep this binary identical.

## Host checks

- 40 Python-driven tests exercise the compiled C code: handover state machine,
  confirmation expiry/target matching, same-application pinning, one close call,
  closure observations, operation/unknown-state refusal, timeout retention,
  Kraken game-pause versus actual work, installed/mounted names, language fallback,
  Unicode decoding, identifier matching, path and buffer bounds.
- An isolated Chromium fixture exercises the actual HTML/JS with simulated HTTP:
  game name above the button and in confirmation, focus on Cancel, Escape cancel,
  no close command before confirmation, rejection keeps the dialog, accepted
  confirmation closes the card, and no JavaScript exceptions.
- These fixtures do not access a PS5. The idle simulator is also checked separately.

## Console setup

| Component | Version |
|---|---|
| Firmware | 13.20 |
| ShadowMount Plus | 1.7beta12 |
| Kraken Mount | 0.4.4 |
| Payload Manager | 0.6.6 |

The first internal idle prototypes also used Payload Manager 0.6.5.
This is one tested setup, not a promise for every version or console.

## Real trials

| Build / test | Evidence and observed result |
|---|---|
| 0.1.0, idle handover | Three recorded transitions, ~6.1 / 7.1 / 6.1 s including the delay |
| 0.1.4, Crisis Core PPSA07810 under Kraken → ShadowMount | User confirmed closure; game disappeared before Kraken stop; manager disappeared; 3.206 s delay; ShadowMount ready; total ~5.8 s after close call |
| 0.1.4, Little Nightmares III PPSA05143 under ShadowMount → Kraken | User confirmed closure; game disappeared before manager stop; ShadowMount disappeared; 3.209 s delay; Kraken ready; total ~8.8 s after close call |
| Games after handover | User launched Little Nightmares III and Crash Bandicoot 4 |
| 0.1.5, Crash Bandicoot 4 → ShadowMount | User saw the game name, confirmed closure and reported successful handover |
| 0.1.5, ASTRO BOT → Kraken | User saw “Jeu ouvert : ASTRO BOT” and the named confirmation, then reported game closure and Kraken startup |

0.1.4 observations combined controller state, manager-specific APIs, process
disappearance and event logs. Only one manager was observed active at a time.
0.1.5 name/confirmation trials are the user's direct console report; they are
not presented as a fresh raw-log capture of each step. The controller deployment
verified the ELF hash, served UI, unchanged manager process and unchanged autoload.
The installed Little Nightmares name was additionally read from app metadata
and checked through the compiled resolver.

## Remaining limits

- Short game launches/handover do not prove full playthroughs or performance.
- Save compatibility and unsaved-progress recovery are not established by these checks.
- Not every USB image type, stale mount, complete kernel-hook restoration or
  low-space case was tested.
- Rest/wake, cold boot, interrupted handover and power-loss recovery need separate tests.
- New firmware/manager APIs can change assumptions; do not update firmware for this tool.

Earlier failed prototypes are documented in [HISTORY.md](HISTORY.md), without downloads.
