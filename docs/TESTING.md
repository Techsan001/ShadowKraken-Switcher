# Manual checks before a public preview

Record exact firmware, manager versions, Payload Manager version, build hash,
game source format and observed result. Never infer game success from an API alone.
Keep private logs locally; redact them before sharing.

## Host checks

1. Build the host core and run `python tests/test_core.py`.
2. Run the simulator and inspect the selector at 1280 × 720. Changing the delay
   must leave it open; accepting a switch must close its card and report steps.
3. Optionally run `node tests/ui.cjs` against a separate Chromium test instance
   with CDP on 127.0.0.1:18098. Do not attach this test to a personal browser session.
4. Build the PS5 ELF from this checkout; record `dist/SHA256SUMS.txt`.

## Console checks — pending

1. Keep the existing working payloads, settings and saves. Close all games and
   manager file operations. Record the original autoload configuration.
2. Load only one controller instance with an existing compatible ELF loader.
   For bootstrap, place its built ELF at `/data/shadowkraken/shadowkraken.elf`
   using the existing file-transfer workflow, then load that ELF. The controller
   registers its own tile while idle. Do not add it to autoload during these tests.
3. Open its tile. Confirm the detected manager and target button. Change delay
   without launching anything. Test controller focus and cancel/back behavior.
4. With ShadowMount active and no game running, select Kraken. Confirm stop,
   cleanup wait, delay, launch and ready notifications. Check only one manager
   remains. Do not force an unmount or kill a manager to make a check pass.
5. Launch a previously working game manually, play, then fully close it.
   Confirm the same save/settings remain available. Record source and result.
6. Repeat Kraken → ShadowMount, then game launch/play/exit. Include USB-mounted
   images, not just idle managers. A game failing after handover is a failed check.
7. Verify the selector refuses switching during a game or file operation.
8. Test rest/wake and cold boot separately, without changing autoload to hide an
   error. Observe whether the selector and active manager recover normally.
9. Compare the original startup sequence and game data afterwards.

Stop on an unknown/ambiguous state, retained mounts or failed cleanup. Record the
result and return to the console's normal recovery procedure; do not loop launches.
These checks do not prove every kernel teardown or power-loss case.
