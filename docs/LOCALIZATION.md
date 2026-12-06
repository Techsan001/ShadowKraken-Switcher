# Console-language localisation — 0.1.6

The selector reads the PS5 system language. It does not use IP location, browser
language, an online translator or an external translation service. All text is
embedded in the ELF. The running payload version appears below the controls.

## Supported catalogues

English, French, German, Spanish, Italian, Portuguese, Dutch, Polish, Czech,
Romanian, Hungarian, Greek, Finnish, Swedish, Danish, Norwegian, Turkish,
Russian, Ukrainian, simplified Chinese, traditional Chinese, Japanese, Korean
and Arabic. Arabic uses right-to-left layout and isolates embedded game/manager
names. Product names and identifiers are not translated.

US/UK English share one catalogue, as do France/Canada French,
Spain/Latin-America Spanish and Portugal/Brazil Portuguese. Game-name lookup
still prefers the exact regional metadata tag, then the shared language,
the game's default language and available fallback metadata.

Unsupported console UI languages (currently Thai, Vietnamese and Indonesian),
an unknown language code or an unreadable system setting fall back to English.
No console setting is changed.

## Complete text coverage

`locales/*.json` contains 24 catalogues with 60 base text keys each. The generator
also composes 16 longer messages from those translated clauses. Interface,
confirmation, notifications, errors and accessibility labels share this source.

For a new visible message, add its key to every catalogue, preserve placeholder
names and order, then run `tools/generate_locales.py`. Missing/extra keys, empty
translations, unsafe format characters or changed placeholders fail the build.
English fallback must not mask an incomplete supported catalogue. See AGENTS.md.

## Validation scope

The 0.1.6 host checks cover all 31 console language codes, regional game-name
fallbacks, key/placeholder coverage and bounded notification buffers. Isolated
browser fixtures cover all 24 catalogues, Arabic RTL, the visible version,
confirmation/cancel behaviour and layout at 1280 × 720. The real idle simulator
also checks images, delay changes, switching and reopening.

These are PC fixtures, not physical-console tests of every language. Console
observations and the exact installed ELF belong in VALIDATION.md. The translations
have not received a native-speaker review in every language; corrections are
welcome. Existing game-close and manager handover protections remain in place.
