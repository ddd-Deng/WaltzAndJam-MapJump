<img src="assets/mapjump.png" width="96" align="right" alt="MapJump">

# MapJump for Waltz and Jam

[简体中文](README_CN.md) · [**Download the latest ZIP**](https://github.com/ddd-Deng/WaltzAndJam-MapJump/releases/latest/download/WaltzAndJam-MapJump.zip) · [Releases & checksums](https://github.com/ddd-Deng/WaltzAndJam-MapJump/releases/latest)

Pick a spot on the **area map** and press **F6** to teleport. You can jump between regions without walking back to a warp station.

Unofficial mod for [Waltz and Jam](https://store.steampowered.com/app/2686570/), Windows x64, Steam build `27499768`. No mod loader needed.

## Install and launch

**Back up your save first.** The mod and the original game use the same saves. Travel between regions can trigger autosaves and change your respawn point.

1. Close the game and leave Steam running. Download **WaltzAndJam-MapJump.zip** under [Release assets](https://github.com/ddd-Deng/WaltzAndJam-MapJump/releases/latest). The **Source code** archives are for developers.
2. In your Steam library, right-click **Waltz and Jam → Manage → Browse local files**.
3. Extract **MapJump.exe** directly into the folder that opens. Keep the filename. The two executables should be side by side.

```text
WaltzAndJam/
├── WaltzAndJam.exe
├── MapJump.exe           ← add this file
├── UnityPlayer.dll
└── WaltzAndJam_Data/
```

4. **Start the game with MapJump.exe** and load your save. You can create a desktop shortcut to it. The regular Steam Play button launches the original game.

## Controls

Open the map in the normal game menu and zoom into a region until you can see individual rooms. Move the in-game cursor with the mouse or controller, then use the keyboard.

| Key | Action |
| --- | --- |
| **F6** | Jump to the cursor. Try a nearby open area first. |
| **F7** | Return to the last departure position in this session. This does not undo saves or story events. |
| **F8** | Cycle overlapping rooms. Hold the cursor still and press **F6** within six seconds. |

If your keyboard uses the function row for media controls, hold **Fn**. Wait for zoom animations, cutscenes and loading screens to finish before jumping.

## What to expect

- **Landing** — MapJump checks the ground and space around the player. Multi-level areas may put you on another floor. Watch for hazards and story triggers.
- **Cross-region jumps** — The game loads the new region through its own warp system. If no suitable landing is found, you stay at the destination station. A same-region jump with no landing leaves you in place.
- **First launch** — Use a writable game folder on a local NTFS drive. The launcher creates a directory junction called `MapJump_Data` pointing to `WaltzAndJam_Data`. **Never clear its contents.** Both names point to the same game files.
- **Updates** — A warning appears on untested game builds. If Steam moves the game to a new drive, check the junction target before launching. To play without MapJump, launch from Steam.
- **Troubleshooting** — In-game notices use Chinese or English based on Windows settings. For a failed jump, [open an issue](https://github.com/ddd-Deng/WaltzAndJam-MapJump/issues) with your game build, room and relevant lines from `MapJump.log`. Remove personal paths before sharing.

## Build and verify

On Windows, use PowerShell 7.2+ and a 64-bit MinGW-w64 toolchain with `g++` and `windres` on PATH. From the repository root, run

```powershell
./build.ps1
./tests/smoke.ps1
```

The `dist` folder contains the ZIP and a SHA-256 checksum. The smoke test uses a synthetic map and a temporary installation under `build`. It checks the archive, placement errors, junction creation and conflicts without running the game. In a real game folder, `MapJump.exe --check` prepares the junction and verifies that the map loads without starting Unity.

[How it works](docs/Architecture.md) · [Build and release workflow](.github/workflows/release.yml)

## Credits and license

Created by ddd-Deng with OpenAI Codex, which generated most of the implementation. Released under the [MIT License](LICENSE). This project is independent of the game's developers and publisher. The game and its assets are not included or covered by this license.
