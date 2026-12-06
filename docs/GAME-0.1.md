# ASTRALIS Game 0.1.0 — First Awakening

Status: design specification, not an implemented game. Game and launcher versions are independent.

## Direction

An original third-person anime action RPG set in a frontier world where ancient magic and abandoned technology coexist. The first release is a polished playable vertical slice, not a city simulator or a monetized gacha. The provisional protagonist is a katana-wielding explorer. Final name, clothing, character design and story remain open to art review.

## First playable release

- A single visually coherent outdoor area (initial target 150–250 m across), with a trail, ruined structure, vegetation, water and a combat clearing. Expand only after frame-time and traversal checks.
- Third-person camera, mouse sensitivity, walk, run, sprint, jump, grounded movement, dodge, collision and camera obstruction.
- One rigged original anime protagonist; stylized skin, face, eyes, hair and outfit, with idle, walk, run, jump, dodge and attack clips. Model and animation should be reviewed incrementally in Blender; procedural geometry alone is not a finished character.
- Katana combat: three-hit combo, enemy telegraph, dodge window, hit detection, hit reaction, health, death and respawn.
- One enemy type and a short encounter. No fake buttons or unfinished gacha features presented as playable.
- Pause, controls, graphics settings, resolution, display mode, rendering scale, volume and local settings persistence.
- Russian and English UI. Original ambient sounds and licensed resources with recorded attribution.
- The player can enter the scene, explore, fight, restart and quit back to the launcher. No external accounts, payments, network service or multiplayer in 0.1.

## Runtime and graphics

- Unity 6 LTS / C#, with HDRP as the visual target and an explicit compatibility benchmark before committing to expensive rendering features.
- Windows x64, D3D12 as the intended main rendering API; investigate compatible fallback and test on the actual RX 470 before requiring ray tracing or high-end features.
- Cel shading, custom character lighting, PBR environment materials, shadows, fog, bloom, LODs, occlusion and instancing where useful. No mandatory ray tracing. Quality settings must be useful, not cosmetic switches.
- Use Blender for real rigged meshes and FBX export, HLSL/Shader Graph where appropriate, and generated or licensed texture resources. Test actual models, topology, deformation and animation transitions.
- Character logic uses fixed-step movement and explicit state transitions. Damage, inventory and future gacha systems should be separate from presentation. ECS only when profiling justifies it.

## Build and distribution

1. Confirm Unity license/activation for GitHub Actions. Never put credentials or license files in the public repository.
2. Pin Unity editor and package versions. Prove a minimal headless Windows build on the available hosted runner before implementing the full slice.
3. Build resource generation and validation independently of Unity; cache dependencies and imported assets appropriately.
4. Run automated EditMode tests for combat, settings, state transitions and game-release manifest creation; run PlayMode tests when runner support permits.
5. Produce Windows x64 output named ASTRALIS.exe, with the matching Unity data directory. Package content-addressed assets using scripts/New-GameRelease.ps1.
6. Upload the immutable assets and update game-current/game-manifest.json last. Validate SHA-256 and install through ASTRALIS Launcher, without replacing the launcher itself.
7. Perform real gameplay and graphical validation on the user's Windows PC. Cloud smoke tests do not establish frame rate, graphics quality or input feel.

## Milestones

- G0: editor activation, reproducible empty build, game-current distribution rehearsal.
- G1: terrain, player controller, camera, temporary rigged character and settings.
- G2: production character art, animation, lighting, environment and audio pass.
- G3: combat encounter, enemy AI, UI, local persistence and tests.
- G4: optimization, crash diagnostics, real-machine acceptance and public Game 0.1.0.
- Future versions: additional characters, progression, story, and then a transparent in-game gacha using earnable fictional currency, without payment integration in the initial releases.

## Acceptance

A fresh installation through the launcher succeeds; the EXE launches on target hardware; keyboard/mouse inputs, settings, terrain collision and combat work; quit and repeat launch are clean; an incremental game update is detected and applied by the launcher. Performance and art quality require separate human review.