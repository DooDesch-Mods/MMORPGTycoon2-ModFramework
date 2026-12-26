# MT2 Mod Framework roadmap

> 🛟 **Need help or found a bug?** Get support at [support.doodesch.de/modframework](https://support.doodesch.de/modframework).

State of [Framework 0.10.0](https://github.com/DooDesch-Mods/MMORPGTycoon2-ModFramework/releases/tag/v0.10.0). Experimental parts can change with a later version. Lua mods change the running world in singleplayer only.

## Available now: Start creating

- Lua mods and C++ plugins
- Game values, texts and icons
- Static GLB scenery

## Next priorities: Connect more mods

- Shared Lua world actions
- Native UI improvements
- Better content workflows

## Longer term: More ways to create

- Animated models
- C# mod support
- Broader multiplayer APIs

Priorities can change. No release dates are promised.

## Feature coverage

| Feature | 0.10.0 | What is covered |
| --- | --- | --- |
| Lua mods and reload | ✅ Available | Write mods with a text editor and reload them while the game runs. If the new code has an error, the old version keeps running. [First mod](quickstart.md). |
| Game values and files | ✅ Available | Change prices, limits, texts, icons, models and windows of the game with a few lines of Lua. Several mods can change the same file. [Change game values](guides/change-game-values.md). |
| Native C++ plugins | ✅ Available | Write DLL plugins with the SDK. They need a game restart after a change. [C++ plugins](experimental/index.md). |
| In-game mod apps | ✅ Available | Windows, overlays, messages, an entry in the Mods window or on the game desktop, own rows in two windows of the game and notices in its alert list. [Windows and apps](recipes/lua-apps.md). |
| Mods that work together | ✅ Available | Call functions of other mods, send events, add console commands and test Lua code in the game. [Example](https://github.com/DooDesch-Mods/MMORPGTycoon2-ModFramework/blob/main/examples/mods/main.lua). |
| Static GLB scenery | ✅ Available | Turn a 3D model into scenery that players can place. Worlds that use it need the package. [3D models](guides/scenery.md). |
| Camera, objects and world actions | ✅ Available | Read and move the camera, change the game speed, find, place, move and remove objects. [API reference](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/reference/index.html). |
| Character design | ◇ Experimental | Create classes, monsters, NPCs and bosses and change their stats, looks, weapons and abilities. [Gameplay functions](experimental/gameplay.md). |
| Actors, quests and Monster Zones | ◇ Experimental | Place, move and remove NPCs, monsters and bosses. Create and change quests, boss phases and monster zones. |
| Dungeon tools | ◇ Experimental | Change cells, themes, light, floors, doors, treasures and monsters of a dungeon. |
| Modular building tools | ◇ Experimental | Place modular buildings and add or remove blocks and entrances, with undo and redo. |
| Terrain, paths and scenery tools | ◇ Experimental | Change regions and terrain, build roads and walls, and paint, group or move scenery. |
| Management and development tools | ◇ Experimental | Change prices, loans, staff, marketing, releases, projects and the server network. |
| Native patches | ◇ Experimental | Run code before or after three game functions. [Hook a game function](experimental/patches.md). |
| Vortex installation | ✅ Available | Install the Runtime and mods with the Vortex Extension. [Install guide](guides/vortex.md). |
| Editor types and agent docs | ✅ Available | Completion for your editor, complete example mods and docs that AI agents can read. [For AI agents](agents/start.md). |
| Multiplayer mods | ◐ Partial | Play together with the separate Multiplayer mod. Mods that only show something and changed game values run in co-op too. Changes to the running world need their own multiplayer support. |
| Animated models and C# | ○ Planned | Not started. Models are static, and mods are written in Lua or C++. |

## How coverage is counted

Each listed feature area counts once. The categories have equal weight. Partial and experimental areas do not count as fully available.

- Available: 9/18 (50.0%)
- Experimental: 7/18 (38.9%)
- Partial: 1/18 (5.6%)
- Planned: 1/18 (5.6%)

This measures the listed feature areas, not overall project completion or stability. The denominator changes when the inventory changes.
