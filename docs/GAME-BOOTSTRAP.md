# ASTRALIS game — technical bootstrap

Status: source written, Unity build not verified. This is a technical 0.0.1 preview, NOT the promised playable 0.1.0 release.

## What is here
- Unity 6.0 project, pinned to 6000.0.23f1 for initial compatibility check.
- Original white ASTRALIS wordmark fading in/out on a dark background, title menu and asynchronous world loading.
- Third-person exploration, procedural training terrain, camera, temporary training avatar, simple blade attack and training opponent.
- Initial renderer is Unity Built-in, with Direct3D 11 first and Direct3D 12 available. HDRP and original rigged anime character art are subsequent production milestones.
- GameCI manual build workflow, Windows x64 artifact, and a guarded game manifest publisher. No public game release is created automatically.

## Move to separate repository
Create a public `IstikFramer/ASTRALIS-Game` repository and grant the GitHub integration access. Copy `game/`, `.github/workflows/game-preview.yml`, `scripts/New-GameRelease.ps1`, `scripts/Publish-Game.ps1` and this document into the new repository. Do not copy the launcher workflow. The new repository's default branch should be main.

## Unity activation
For the free Personal license, follow https://game.ci/docs/github/activation/ and configure `UNITY_LICENSE`, `UNITY_EMAIL`, `UNITY_PASSWORD` as repository Actions secrets. Never commit or send them in chat. Then manually run Build ASTRALIS game (technical preview). If activation or the build fails, fix before attempting distribution.

## Release gate
The technical preview is an artifact for development and must not be published as game 0.1.0. Once the full playable version has been tested and approved, package the Windows x64 build and use the guarded publisher from ASTRALIS-Game. It uploads content-addressed binaries first and the manifest last. Launcher 0.4.1 polls `ASTRALIS-Game/releases/download/game-current/game-manifest.json`. Updates to the game do not require new launcher releases.

Game manifest schema 1 supports files below 2 GiB and GitHub release asset limits; large content needs bundling or a later chunked storage schema.
