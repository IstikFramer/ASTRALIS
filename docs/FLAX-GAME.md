# ASTRALIS Game 0.1.0 — Awakening

First Flax Engine foundation, independent of the launcher. The scope was revised: no world, character, combat or gacha yet.

- Flax 1.10.6705 pinned for the initial build experiment, .NET 8, C# scripting, native Flax UI.
- Original monochrome fade-in/out logo, entry screen, local profile creation and editing, UID, menu and language setting.
- Offline profile only. No password collection, online identity, account server or network login. Saved outside version directories under LocalAppData/ASTRALIS/GameProfile.
- Initial test uses a null graphics backend to check the actual cooked player, scene script startup and profile persistence. Visual quality, input and rendering on the target GPU still require real PC testing.
- CI builds the editor and Windows runtime from official source, cooks the game, validates executable startup, and generates the launcher manifest only if successful. No public game release is created by this experimental branch.
- The existing launcher 0.4.2 reads game-current/game-manifest.json from IstikFramer/ASTRALIS-Game. That public repository must be created and authorized before release. Move the flax directory, game workflow and game distribution scripts into the dedicated repository; adapt the workflow trigger to main.
- Do not publish engine editor binaries as game files. Review Flax's EULA before distributing a cooked release: https://flaxengine.com/licensing/
- Next: visual polish and review, then original Blender character assets, world and rendering tests. The previous Unity bootstrap remains preserved.
