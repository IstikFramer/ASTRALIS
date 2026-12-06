# ASTRALIS — Beyond the Horizon

Native Windows x64 launcher for the upcoming anime action RPG.

## Launcher 0.3.0 — Reimagined

- C++17 / Win32 / Microsoft Edge WebView2 with packaged local HTML, CSS and JavaScript. No remote page can issue native bridge commands.
- Russian and English UI, compact navigation, animated scenery, optional local video background, news and update notes.
- Automatic update polling every minute, including while minimized and when configured to stay in the tray.
- In-client update dialog, real downloaded bytes, rate, ETA and configurable download speed limit.
- Launcher update downloads are verified against the GitHub release asset digest; a separate helper waits for exit, runs the installer silently, validates the requested version and starts the client again. It backs up and attempts to restore application files if installation or startup checks fail.
- Existing launcher 0.2.1 still uses its visible installer when upgrading to 0.3.0. Subsequent upgrades from 0.3.0 use the silent helper.
- Optional startup with Windows, tray behavior, game directory, game repair, cache cleanup and logs.
- The game is not yet released. The Play button remains disabled until a real game is published.

[Launcher releases](https://github.com/IstikFramer/ASTRALIS/releases)

## Background art

Temporary, non-canonical artwork by David Revoy (displayed with ordinary CSS overlays and camera scaling, not AI-derived or represented as ASTRALIS original art):
- [Episode 38 The Healer landscape](https://www.peppercarrot.com/en/viewer/wallpapers__2023-04-26_Episode-38-The-Healer-landscape_by-David-Revoy.html)
- [Point of View](https://www.peppercarrot.com/en/viewer/wallpapers__2022-12-18_Point-of-View_by-David-Revoy.html)

Both are [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) as stated by the author. Artwork credit is visible in the launcher. These scenes are animated stills; the UI also accepts a locally bundled `ui/background.mp4` if supplied in a future release. No video asset is included in 0.3.0.

## CI

GitHub Actions restores a pinned WebView2 SDK, downloads and verifies the artwork files and signed Microsoft runtime bootstrapper, compiles the native host, smoke-tests the actual WebView2 UI, runs game-updater tests, builds and tests the installer, tests silent upgrade and failure rollback, then publishes release assets. Post-publication tests verify the public release upgrade and streamed download.

## Future game release

Generate the game assets and manifest:
```powershell
./scripts/New-GameRelease.ps1 -GameDirectory ./game-build -OutputDirectory ./game-release -Version 0.1.0 -Entrypoint ASTRALIS.exe
```

The launcher reads the public release tag `game-current` and asset `game-manifest.json`. Upload all new content-addressed .bin assets to that release first; publish/replace the manifest last. Keep old assets available for downloads already in progress. Do not mix launcher and game tags. Each file must be below 2 GiB and releases must stay within GitHub asset limits. A future packaging pipeline should chunk oversized files and bundle tiny resources.

Manifest trust currently relies on HTTPS and control of the GitHub repository; SHA-256 protects against corruption, not a compromised repository. Independent manifest signing, resumable downloads, block-level patching, and production-grade rollback UI are future work. Never commit signing keys or Unity license credentials.

Game versions are installed under the configured game directory; `active.txt` selects the active version. Old versions are retained until cleanup is implemented. Saves should live outside version directories.

The project is public; no license for redistribution of source is granted by this README. Third-party artwork retains its own license.
