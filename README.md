# INKBLADE

A fast-paced 2D **C++20** stickman action roguelike where you battle through **infinite scaling waves**, draft stackable synergies between waves, and challenge multi-phase bosses every 5 waves.

Built 100% in C++20 using native Windows APIs (**Win32 + GDI+ + WinMM procedural audio**) with **zero external runtime dependencies** — just double-click `Inkblade.exe` to play!

## Controls

| Action | Keys |
| :--- | :--- |
| Move | `W A S D` or `Arrow Keys` |
| Aim & Attack | `Mouse` + `Left Click` (hold to auto-attack) or `J` |
| Dash (with i-frames) | `Shift` or `Right Click` |
| Special Skill | `Q`, `E`, or `Space` |
| Toggle Auto-Aim | `F` |
| Pause / Stats | `P` or `Esc` |
| Mute / Unmute Sound | `M` |
| Draft Card / Shop | Click card or press `1` / `2` / `3` (`R` Reroll, `H` Heal) |

## Gameplay & Mechanics

- **5 Playable Stickman Stances**:
  - **Ink Ronin** (`Katana`) — Balanced sweeping slashes; Special: *Crimson Whirlwind* 360° burst
  - **Shadow Rogue** (`Twin Daggers`) — Blazing attack speed, high crit, 3 dashes; Special: *Kunai Fan*
  - **Wind Archer** (`Longbow`) — Piercing long-range arrows; Special: *Arrow Storm* volley
  - **Arcane Monk** (`Void Staff`) — Homing arcane bolts; Special: *Arcane Nova* shockwave
  - **Iron Titan** (`Great Hammer`) — Heavy knockback & high HP; Special: *Earthshaker* slam
- **Infinite Wave Scaling**: Endless waves with escalating enemy counts, elite modifiers, telegraphed spawns, and **Endless** or **Nightmare (1.5x Shards)** modes.
- **Boss Waves (Every 5 Waves)**: Face *Kurogane, The Crimson Ronin*, *Vexis, Twin-Star Marksman*, *Goliath, Iron Colossus*, and *Nihilus, The Endless Monarch* with multi-phase attacks and higher-cycle scaling.
- **24 Stackable Upgrades**: Draft from Common, Uncommon, Rare, and Mythic relics after every wave (*Storm Conduit* Chain Lightning, *Orbiting Shuriken*, *Shadow Clone* dash decoys, *Volatile Finale*, *Rime Presence*, *Serrated Ink* Bleed, *Ricochet*, *Bloodlust*, *Executioner's Vow*, and *Ink Phoenix* revive).
- **Ink Shrine Meta-Progression**: Collect Ink Shards during runs to permanently upgrade HP, Damage, Speed, Crit, and Greed (`save.dat`).

## Opening & Building in VS Code / Visual Studio

1. Open the folder (or double-click `Inkblade.code-workspace`) in **Visual Studio Code**, or open the folder in **Visual Studio 2022**.
2. Press **`Ctrl+Shift+B`** in VS Code (configured in `.vscode/tasks.json`) or double-click `build.bat` to compile `Inkblade.exe`.
3. Press **`F5`** to build and debug, or run `Inkblade.exe` directly.
4. You can also build with CMake (`CMakeLists.txt`) or MinGW `mingw32-make` (`Makefile`).

## Project Structure

```text
stickman-roguelike-cpp/
├── Inkblade.exe              # Standalone Windows executable (no DLLs required)
├── Inkblade.code-workspace   # VS Code workspace file
├── CMakeLists.txt            # CMake build configuration
├── Makefile                  # Make build configuration
├── build.bat                 # One-click Windows build script
├── LICENSE                   # MIT License
├── .vscode/                  # VS Code build, debug, and IntelliSense settings
└── src/
    ├── main.cpp              # Win32 window, input, and double-buffered GDI+ loop
    ├── types.hpp             # Core math helpers, entities, projectiles, UI structs
    ├── data.hpp/.cpp         # Stances, 24 upgrades, enemy/boss stats, meta-shop
    ├── audio.hpp/.cpp        # Procedural C++ waveOut SFX synthesizer (WinMM)
    ├── game.hpp/.cpp         # Combat, infinite wave director, AI, save.dat persistence
    └── renderer.hpp/.cpp     # GDI+ articulated stickmen, FX, HUD, and menus
```
