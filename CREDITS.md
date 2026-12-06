# Credits and provenance

ShadowKraken Switcher was conceived from the user's requested PS5 workflow and
developed with the assistance of **OpenAI Codex**. The project maintainer reviews
the changes and performs console usage tests. This is not an official OpenAI,
Sony, ShadowMount Plus or Kraken Mount release.

- **drakmor / ShadowMountPlus**: STOP mechanism, operation/status API and the
  original wizard icon (`web/shadow.png`). GPL-3.0; license in `LICENSES/`.
- **quer3q / Kraken Mount**: quit protocol, process/API identification references,
  web-tile approach and the original kraken icon (`web/kraken.png`).
  GPL-3.0-or-later; license in `LICENSES/`.
- **itsPLK / PS5 Payload Manager**: payload discovery/launch API and tile schema.
  Home-screen return references originate in unified-autoloader, LightningMods
  and etaHEN. GPL-3.0 references are pinned in `docs/UPSTREAM.md`.
- **John TÃ¶rnblom and PS5 payload SDK contributors**: SDK v0.43, runtime,
  notification layout and system-call interfaces. The SDK has its own GPL/BSD
  notices; use the matching upstream source when building/distributing its runtime.

The combined circular icon (`assets/shadowkraken-icon-v2.png`, `web/icon.png`)
was generated with OpenAI's image generation tool using the two attributed
upstream icons as visual references, then resized to 512 Ã— 512. Its prompt is
recorded in `assets/icon-v2-generation.txt`. It is not an upstream official logo.

The project code uses GPL-3.0-or-later. Preserve upstream attribution and license
notices when redistributing the referenced assets or adapted code. No upstream
payload executable, console firmware, game, key or save is bundled. The separate
release SDK source archive provides the free SDK/runtime source and its notices;
see `docs/SDK-SOURCE.md`.
