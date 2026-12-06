# ASTRALIS — Beyond the Horizon

Native Windows x64 launcher for the upcoming anime action RPG.

## Launcher 0.2.0

- C++17 / Win32 / GDI+; original procedural landscape, subtle animation, mouse parallax, reduced-motion setting.
- Per-user LZMA2 installer and portable ZIP.
- GitHub-hosted game manifest, SHA-256 integrity verification, reuse of unchanged local files, staged installation and activation.
- No game build exists yet. The launcher reports this instead of displaying a fake Play state.
- Checks game and launcher releases at startup and once per minute while open, including when minimized. New launcher releases are offered via an in-app button; the installer is downloaded and checked against the GitHub asset SHA-256 digest before opening. The initial upgrade from 0.1.0 requires installing 0.2.0 once manually. Background is procedural 2D artwork, not a rendered anime video.

[Launcher release](https://github.com/IstikFramer/ASTRALIS/releases/tag/launcher-v0.2.0) (available only once CI publishes it).

## CI

The launcher workflow compiles Windows x64 with MSVC, renders the landscape art, runs a native drawing smoke test, runs updater integration tests, builds an Inno Setup installer, installs it in a temporary directory, smoke-tests the installed app, and publishes artifacts only if all steps pass.

## Future game release

Generate the game assets and manifest:
```powershell
./scripts/New-GameRelease.ps1 -GameDirectory ./game-build -OutputDirectory ./game-release -Version 0.2.0 -Entrypoint ASTRALIS.exe
```

The launcher reads the public release tag `game-current` and asset `game-manifest.json`. Upload all new content-addressed .bin assets to that release first; publish/replace the manifest last. Keep old assets available for downloads already in progress. Do not mix launcher and game tags. Each file must be below 2 GiB and releases must stay within GitHub asset limits. A future packaging pipeline should chunk oversized files and bundle tiny resources.

Manifest trust currently relies on HTTPS and control of the GitHub repository; SHA-256 protects against corruption, not a compromised repository. Independent manifest signing, unattended launcher installation, resumable downloads, block-level patching, and production-grade rollback UI are future work. Never commit signing keys or Unity license credentials.

Game versions are installed under the configured game directory; `active.txt` selects the active version. Old versions are retained until cleanup is implemented. Saves should live outside version directories.

The project is public; no license for redistribution of source is granted by this README.
