# Changelog

## 0.1.6 — 6 December 2026

- Automatic PS5 system-language selection, with 24 complete offline catalogues,
  Arabic RTL, translated notifications/errors/confirmations/accessibility labels
  and English fallback for unsupported or unreadable console language settings.
- Running version visible in the selector; game-name metadata follows the console
  language, including regional fallback.
- Shared catalogue validation rejects missing translations and altered placeholders.
- 45 compiled-core/resolver/localisation tests, all 24 browser locale fixtures,
  close-confirmation checks and the separate idle simulator passed on PC.
- Installed on the PS5 at idle: French system language detected, served assets
  and ELF checked, existing manager process, delay and autoload preserved.
- No additional selector feature or advanced payload mode. Physical-console
  checks did not change languages or replay game closures. See docs/LOCALIZATION.md.

## 0.1.5 — 6 December 2026

**First basic public release (experimental).**

- One small selector between ShadowMount Plus and Kraken Mount, with configurable
  delay, clean-stop observation, return to Home and progress notifications.
- Explicit confirmation to close the same identified running game before handover.
- Open-game name above the button and in confirmation; installed PS5 appmeta lookup,
  mounted metadata fallback, French/default-language and Unicode handling.
- Guarded operation/unknown-state handling and bounded worker-stack usage.
- 40 compiled-core/resolver tests and isolated browser checks; real console
  handovers and game launches documented in docs/VALIDATION.md.

Internal 0.1.0–0.1.4 iterations, including failed attempts and fixes, are described
in docs/HISTORY.md. They are not offered as downloadable public releases.
