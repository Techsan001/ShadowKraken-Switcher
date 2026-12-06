# Validation — first public baseline 0.1.5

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
