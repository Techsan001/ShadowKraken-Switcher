# Test procedure and remaining coverage

Record firmware, manager versions, source format and exact ELF SHA-256.
[VALIDATION.md](VALIDATION.md) records completed trials; this is a repeatable checklist.

## Host

1. Build with `python tools/build_core.py`.
2. Run `python -m unittest discover -s tests -p 'test_*.py' -v` (40 tests at 0.1.5).
3. The idle simulator is `python tools/preview.py`, on PC port 18099 only.
4. Browser fixtures use a separate Chromium instance with CDP on 127.0.0.1:18098.
   `tests/ui.cjs` uses the idle simulator; `tests/ui-close.cjs` injects simulated
   HTTP responses into the real HTML/JS. Never attach these to a personal browser.
5. Build the PS5 ELF, record its hash and compare the release manifest.

## Console

1. Preserve the existing working payloads, settings and saves. Install the
   controller with games/file operations closed, following INSTALL.md.
2. Check active-manager detection, delay controls, controller focus and cancel/back.
3. With Kraken active, manually launch a previously working game. Return to Home
   without closing it. Open ShadowKraken and check its displayed name.
4. Choose the other manager. Cancel once: no game should close. Reopen the choice,
   verify the named confirmation, then accept when ready to close the game.
5. Observe game closure **before** manager stop, manager/process cleanup, the
   configured delay, and only then the other manager ready. Check errors/timeouts.
6. Manually launch a working game under the new manager. Record its actual launch
   or gameplay separately from the service's reported state.
7. Repeat in the reverse direction, including an installed game with central appmeta.
8. Test file-operation/unknown-state refusals separately; do not terminate a real
   transfer just to test a button. Confirm autoload remains unchanged.
9. Rest/wake, cold boot, USB image variants, long sessions, saves and power-loss
   recovery remain separate checks and are not implied by a successful handover.

Keep raw console logs and addresses private. Publish only a redacted result,
versions and hashes. Do not force-unmount or kill managers to make a test pass.
