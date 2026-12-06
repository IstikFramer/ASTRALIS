# ASTRALIS — Beyond the Horizon

Native Windows x64 launcher for the upcoming anime action RPG.

## Launcher 0.4.2 — Game Handoff

- C++17 / Win32 / Microsoft Edge WebView2 with packaged local HTML, CSS and JavaScript. No remote page can issue native bridge commands.
- Resident tray mode is enabled by default; close the window to keep polling. Use the tray context menu to exit completely. Optional Windows startup opens the client in the tray.
- Hidden/minimized WebView2 rendering is suspended where supported; the native updater remains active. Polling is normally every 60 seconds with backoff after failures.
- Windows tray notifications, opt-in automatic launcher and game updates, silent installer helper, restart and application-file backup.
- Downloads display measured bytes, speed, ETA and configurable speed limit. Release digests are validated before launching the installer. Game processes started by the launcher are tracked to prevent patching while playing.
- Two locally generated 24 FPS cinematic camera loops from licensed landscape stills, fallback images and original procedural ambient music (off by default). These are not hand-animated 3D scenes.
- Russian and English UI, news, logs, cache cleanup and graphics/media controls.

[Launcher releases](https://github.com/IstikFramer/ASTRALIS/releases)

- Game language is passed on launch, early process exit is reported, and an installation disk-space check runs before staging files. The client can hide in the tray during gameplay and reopen after exit. The isolated Windows launch fixture tests these updater launch guards; it is not a game release.

## Game

The launcher automatically switches between Coming soon, Install, Play and Update using the published game manifest. It displays the installed and available game versions separately. The dedicated game repository still needs to be created and authorized. The technical Unity source is staged on the `game-bootstrap` branch, not in the launcher main branch.


See [Game 0.1.0 specification](docs/GAME-0.1.md). No playable game has been published yet. Unity activation and the initial Windows build must be validated before production.

## Background art

Temporary, non-canonical artwork by David Revoy (displayed with ordinary CSS overlays and camera scaling, not AI-derived or represented as ASTRALIS original art):
- [Episode 38 The Healer landscape](https://www.peppercarrot.com/en/viewer/wallpapers__2023-04-26_Episode-38-The-Healer-landscape_by-David-Revoy.html)
- [Point of View](https://www.peppercarrot.com/en/viewer/wallpapers__2022-12-18_Point-of-View_by-David-Revoy.html)

Both are [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) as stated by the author. Artwork credit is visible in the launcher. CI creates two local looping MP4 camera animations from these stills. The underlying artwork is credited in the UI. The generated ambient track is original procedural audio.

## CI

GitHub Actions restores a pinned WebView2 SDK, downloads and verifies the artwork files and signed Microsoft runtime bootstrapper, compiles the native host, smoke-tests the actual WebView2 UI, tests background WebView2 suspension, runs game-updater tests, builds and tests the installer, tests silent upgrade and failure rollback, then publishes release assets. Post-publication tests verify the public release upgrade and streamed download.

## Future game release

Generate the game assets and manifest:
```powershell
./scripts/New-GameRelease.ps1 -GameDirectory ./game-build -OutputDirectory ./game-release -Version 0.1.0 -Entrypoint ASTRALIS.exe
```

The launcher reads the separate public repository `IstikFramer/ASTRALIS-Game`, release tag `game-current` and asset `game-manifest.json`. Upload all new content-addressed .bin assets to that release first; publish/replace the manifest last. Keep old assets available for downloads already in progress. Launcher releases remain in ASTRALIS; game builds and manifests are published only in ASTRALIS-Game. Launcher and game versions are independent. Each file must be below 2 GiB and releases must stay within GitHub asset limits. A future packaging pipeline should chunk oversized files and bundle tiny resources.

Manifest trust currently relies on HTTPS and control of the GitHub repository; SHA-256 protects against corruption, not a compromised repository. Independent manifest signing, resumable downloads, block-level patching, and production-grade rollback UI are future work. Never commit signing keys or Unity license credentials.

Game versions are installed under the configured game directory; `active.txt` selects the active version. Old versions are retained until cleanup is implemented. Saves should live outside version directories.

The project is public; no license for redistribution of source is granted by this README. Third-party artwork retains its own license.
