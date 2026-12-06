# ShadowKraken Switcher development rules

- Keep the main selector simple: manager switch button, delay, open-game name,
  version. Disk monitoring and advanced payload management are outside the
  currently approved scope. Future advanced modes require a separate discussion.
- Every new user-visible string must use the shared localisation catalogue:
  interface, confirmations, notifications, errors and accessibility labels.
  Never ship a feature translated only partly. Product/game names, identifiers,
  protocol tokens and the version number remain literal.
- Add every new base key to **all 24 supported locale JSON files** with the same
  placeholders. `tools/generate_locales.py` must reject missing/extra keys,
  empty values or changed placeholders. English fallback is for an unsupported
  console language or unreadable system setting, not a way to leave translations
  incomplete in a supported language.
- Include localisation, RTL, version and bounded-message checks in relevant
  tests. Keep all operation/refusal/confirmation protections intact.
- Distinguish host/browser fixtures, console API observations and actual user
  play tests. Do not change the console language just for a test without consent.
- Follow docs/RELEASE_CHECKLIST.md for versioned releases. Never overwrite an
  existing release or silently claim untested console coverage.
