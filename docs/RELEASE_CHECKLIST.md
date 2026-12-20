# Versioned release procedure

0.1.5 is the first basic public release, explicitly authorized by the maintainer
after real console trials. Earlier failed binaries are not release assets.

For each later version:

1. Change `src/version.h`, the build message and CHANGELOG.md; update docs for
   final behavior. Keep the development history truthful.
2. Build from the repository with the pinned SDK; run the compiled-core and
   browser checks. Run appropriate console trials and record the exact ELF hash.
   For localisation changes, validate every catalogue and placeholder, the version
   footer and Arabic RTL. Distinguish browser coverage from console-language tests;
   do not change console settings merely to expand test coverage without consent.
3. Review tracked files and history: no keys, credentials, private addresses,
   raw console logs, saves, games or machine-specific deployment scripts.
4. Check credits and redistribution notices. Include the matching free SDK
   source archive alongside the release when distributing its linked runtime.
5. Commit the reviewed source. With a clean tree, run
   `python tools/package_release.py --sdk-source PATH_TO_SDK_V043_SOURCE`.
   This creates files under ignored `dist/release-vVERSION/` and never uploads.
6. Inspect the ELF/ZIP, manifest, source snapshots and SHA256SUMS.txt. Ensure
   the source commit matches the intended tag and console-tested artifact.
7. Create the version tag and an experimental GitHub prerelease with the reviewed
   files. Version numbers are not reused; preserve older working public releases.
8. Verify the public release and anonymously readable download URLs.
9. Update the version, release URL, date and SHA-256 in `payloads.json`
   after verifying the public ELF. Keep the existing payload ID and filename
   so Payload Manager can update the same catalog-managed copy.

Host CI checks the source; it does not automatically publish binaries or change
repository visibility. Publishing is an explicit maintainer operation.
