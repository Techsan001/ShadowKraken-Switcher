# ShadowKraken Switcher

<img src="assets/shadowkraken-icon-v2.png" alt="ShadowKraken Switcher" width="180">

**0.1.8 — experimental PS5 selector for ShadowMount Plus and Kraken Mount.**

**Première version publique de base : 0.1.5.** Fermeture confirmée du jeu et
basculement testés sur une vraie PS5 dans les deux sens.
[Présentation et installation en français](docs/README.fr.md).

Version **0.1.8** can recover when both managers are already running. Choose
which manager to keep and confirm the selector's named stop action.
Version **0.1.6** introduced automatic console-language localisation
(24 languages) and the displayed running version.
See [localisation and test scope](docs/LOCALIZATION.md).

Switch between **ShadowMount Plus** and **Kraken Mount** from one small selector.
It shows the current manager and the open game's name. If a game is running,
it asks for confirmation before closing that specific game. It then requests
a clean manager stop, waits for observed process/mount cleanup, waits a
configurable delay (3 seconds by default), and launches the other manager.

When both managers are idle and their status can be verified, **Keep Kraken
Mount** and **Keep ShadowMount Plus** stop the other process. The selector checks
that the requested manager is ready after the stop. If the stop fails, the
selector reports the error and displays the observed process states.

Developed with the assistance of **OpenAI Codex** from the maintainer's workflow.
The maintainer performed the console usage tests. See [credits](CREDITS.md).
Independent of the original mounters and of the separate
[MNeroba/Ribelio ShadowKraken project](https://github.com/Ribelio/ShadowKraken).

## Download and install

[Release v0.1.8 — ELF, installation ZIP and checksums](https://github.com/Techsan001/ShadowKraken-Switcher/releases/tag/v0.1.8)

- **ZIP:** ready-to-load `shadowkraken.elf`, installation guide, credits and licenses.
- **Standalone ELF:** the same payload, with a versioned download filename.
- **SHA256SUMS.txt:** SHA-256 values for the attached release files.
- Source archives are for building; they are not installable PKGs.

This is an **ELF payload**, not a PKG. Install steps, updating and rollback:
[INSTALL.md](docs/INSTALL.md). It uses the managers and Payload Manager already
present on a compatible console; it does not install a jailbreak or either manager.

## What was actually tested

On 6 December 2026, firmware **13.20**, ShadowMount Plus **1.7beta12**, Kraken
Mount **0.4.4**, Payload Manager **0.6.6**:

| Console test | Observed result |
|---|---|
| Crisis Core open under Kraken → confirm close → ShadowMount | Game closed, Kraken exited, ~3 s delay, ShadowMount ready |
| Little Nightmares III open under ShadowMount → confirm close → Kraken | Game closed, ShadowMount exited, ~3 s delay, Kraken ready |
| Launch games after handover | Little Nightmares III and Crash Bandicoot 4 launched |
| 0.1.5: Crash → ShadowMount, then ASTRO BOT → Kraken | Names shown in selector/confirmation; user confirmed game closure and both handovers |

The historical 0.1.6 has **45 compiled-core/resolver/localisation tests** and browser
coverage of all 24 languages, close confirmations and the idle simulator. On the
console, French language detection, served assets and preservation of the active
manager/autoload were checked at idle; the game trials above remain 0.1.4/0.1.5
observations. The release ELF matches the installed 0.1.6 payload; SHA-256 is in
[VALIDATION.md](docs/VALIDATION.md).

These are launch and handover checks, not long playthroughs or a promise for
every game, firmware, USB image format, kernel hook, save, rest/wake or power-loss
case. The project remains experimental. Full [validation record](docs/VALIDATION.md).

## Behavior

- Shows only the other manager's button while one is active.
- Shows **Jeu ouvert : [game name]** above the button and names that game in confirmation.
- Resolves installed PS5 names through app metadata; mounted-game metadata is the
  fallback. The PPSA/CUSA remains visible when no readable name is available.
- Cancel/back closes no game. Unsaved progress can be lost when confirming closure.
- Uses the console application-close API, checks that the same application is
  still running, and waits for closure before stopping its manager.
- Refuses handover during a file/install operation, duplicate-manager or unknown state.
- Keeps the current manager if closure or cleanup fails; does not force-unmount or
  kill either manager to get past a failed check.
- Returns to Home after acceptance and reports progress through notifications.
- Leaves Payload Manager's automatic startup sequence unchanged.

This selector coordinates the existing managers. It does not merge their engines,
run them simultaneously, or change a game's loading speed or compatibility.

## Addresses

| Address | Purpose |
|---|---|
| `http://<PS5-IP>:8099/` | View the PS5 selector/state from a computer |
| `http://127.0.0.1:8099/` on PS5 | Selector opened by the console tile; accepts switching commands |
| `http://127.0.0.1:18099/` on PC | Optional PC-only simulation |

**8099 is the PS5 interface port. 18099 is only the simulator.** Port 8099 is not
an ELF upload port. The console tile is named **ShadowKraken**; this short name,
`SKRK00001` and `/data/shadowkraken/` are retained from the tested build.
LAN state reads are unauthenticated; commands are restricted to the console-local
browser/origin. Keep the service on a trusted LAN.

## Build and checks

Python 3 and a C compiler are needed for PC checks. Building the ELF on Windows
also needs LLVM (`clang`, `ld.lld`) and the free PS5 payload SDK **v0.43**.
No Sony proprietary SDK or game data is used or distributed by this project.

```powershell
.\build.ps1 -SdkPath 'C:\path\to\ps5-payload-sdk'
python -m unittest discover -s tests -p 'test_*.py' -v
```

Host checks only, on Windows/Linux/macOS:

```sh
python tools/build_core.py
python -m unittest discover -s tests -p 'test_*.py' -v
python tools/preview.py
```

The simulator never contacts a console. Its normal server demonstrates idle
handover; the separate close-dialog browser fixture simulates an open game.
See [TESTING.md](docs/TESTING.md) and [release procedure](docs/RELEASE_CHECKLIST.md).

## Development history

0.1.5 is the first downloadable public baseline. Earlier internal prototypes,
including the failed 0.1.2/0.1.3 attempts, are explained in
[HISTORY.md](docs/HISTORY.md); their executables are not offered as releases.
Future versions will get their own version, source tag, ELF and checksums.

Code: **GPL-3.0-or-later**. [CREDITS.md](CREDITS.md), [LICENSES/](LICENSES/),
[pinned upstream sources](docs/UPSTREAM.md). No games, keys, saves, console logs,
upstream mounter executables or console firmware are bundled.
