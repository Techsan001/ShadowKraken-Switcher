# ShadowKraken Switcher

<img src="assets/shadowkraken-icon-v2.png" alt="ShadowKraken Switcher" width="180">

**Experimental PS5 selector — private preparation, not a public release.**

A compact home-screen selector for switching between **ShadowMount Plus** and
**Kraken Mount**. It requests a clean stop, waits for the observed process and
mount cleanup, waits a configurable delay, then starts the other payload through
Payload Manager. The default delay is 3 seconds.

Developed with the assistance of **OpenAI Codex**, from a user's requested workflow.
See [credits](CREDITS.md). This project is independent of the original mounters
and of the separate [MNeroba/Ribelio ShadowKraken project](https://github.com/Ribelio/ShadowKraken).

**Expérimental : développé avec l'aide d'OpenAI Codex.** Les essais PC et les
basculements sans jeu déjà observés ne prouvent pas la compatibilité des jeux
après changement de gestionnaire. Les derniers essais doivent précéder toute
publication publique. [Présentation française](docs/README.fr.md).

## What the selector does

- Shows the detected active manager and only offers the other manager when one is active.
- Offers both choices when neither is active and the observed state allows a launch.
- Keeps the selector open while changing its delay (0–15 seconds).
- Returns to the PS5 home screen after an accepted choice and sends progress notifications.
- Refuses a switch when a game, an operation, duplicate managers or an ambiguous state is detected.
- Leaves Payload Manager's automatic startup sequence unchanged.

It does not merge the two engines, provide a new mounting backend or make the
standard payloads run simultaneously. It does not improve a game's compatibility
or loading speed. A successful process handover is not proof of complete kernel
hook restoration or of a game's subsequent launch. See [validation](docs/VALIDATION.md).

## Current development target

| Component | Version used for the recorded prototype checks |
|---|---|
| PS5 firmware | 13.20 |
| ShadowMount Plus | 1.7beta12 |
| Kraken Mount | 0.4.4 |
| Payload Manager | 0.6.5 |
| PS5 payload SDK | 0.43 |

These are tested development inputs, not a compatibility promise for other versions.
Do not update console firmware for this project. The upstream references are pinned
in [UPSTREAM.md](docs/UPSTREAM.md).

## Build and local simulation

**PS5 network address:** open `http://<PS5-IP>:8099/` from a computer to view the
selector and its state. Switching commands are accepted only from the PS5-local
browser, normally opened by the console tile. **18099 is not the PS5 port.**

The host simulation uses the same C transition engine as the payload, with simulated
hardware callbacks. Python 3 and a C compiler are needed; it never contacts a console.

```sh
python tools/build_core.py
python tests/test_core.py
python tools/preview.py
```

For this PC-only simulation, open `http://127.0.0.1:18099`. The page explicitly
identifies simulation mode. This address does not connect to the PS5 or its ELF.

For the PS5 ELF on Windows, install LLVM (including `ld.lld`), Python 3, GCC for
the host core, and PS5 payload SDK v0.43. No dependencies are downloaded by the build.

```powershell
.\build.ps1 -SdkPath 'C:\path\to\ps5-payload-sdk'
```

Alternatively set `PS5_PAYLOAD_SDK`. Outputs are `dist/shadowkraken.elf` and
`dist/SHA256SUMS.txt`; generated output is excluded from Git. The repository does
not publish a binary release during this private preparation phase.

## Console testing

Follow the [manual test procedure](docs/TESTING.md). Use one manager at a time.
Keep games and file operations closed before requesting a handover. This is a
prototype to evaluate on an existing compatible setup, not an installer for a
jailbreak or either mounter.

The controller's HTTP port is **8099**. It registers its own tile `SKRK00001` and
uses `/data/shadowkraken/`. These legacy internal identifiers remain stable for
the local prototype; the display name is **ShadowKraken Switcher**. The first
load does not switch managers. Do not add it to automatic startup for these tests.

| Address | Purpose |
|---|---|
| `http://<PS5-IP>:8099/` | PS5 selector over the network (state viewing) |
| `http://127.0.0.1:8099/` on the PS5 | Console selector, including switching commands |
| `http://127.0.0.1:18099/` on the PC | Optional PC simulation only |

Port 8099 serves the interface after the ELF has been loaded. It is not an ELF
upload port; loading the ELF is done with your existing payload loader.

State reads are available on the LAN without authentication. Mutating requests
are restricted to the console-local browser and origin. This is not a remotely
authenticated administration service; keep the interface on a trusted LAN.

## Status and contribution

Read [VALIDATION.md](docs/VALIDATION.md) before treating a check as console evidence.
The remaining tests include real games after handover in both directions, active
USB images, controller navigation and rest/wake behavior. The separate visual
preparation in this repository has not been installed over the current console build.

Before a future public release, follow [RELEASE_CHECKLIST.md](docs/RELEASE_CHECKLIST.md).
Do not include console logs, addresses, save data or game files in a report.

Code: **GPL-3.0-or-later**. Source assets and upstream references are credited in
[CREDITS.md](CREDITS.md); license copies are in `LICENSES/`.
