---
title: What you can mod
---

# What you can mod

Find your idea in the tables below. Each row links to the functions you need.

- **Stable** functions keep working in every 1.x version of the Lua API.
- **Experimental** functions work on the supported game build and can change in a later version.
- Everything that **changes the running world** works in singleplayer only. Changed game values and mods that only show something also run in co-op, see [Co-op](how-mods-work.md#co-op).

## Game values and files

This is the easiest start: [change game values](change-game-values.md) with one line per value. All of it is stable and works after a restart of the game.

| I want to | Start with |
| --- | --- |
| Change building costs, inn capacity, salaries or upkeep | [`data.set`](../reference/functions/data-set.md) |
| Change capacity, reach and cost of servers and cables | [`data.set`](../reference/functions/data-set.md) |
| Make technologies cheaper, faster or available earlier | [`data.set`](../reference/functions/data-set.md), [`data.remove`](../reference/functions/data-remove.md) |
| Change texts or a translation | [`data.set`](../reference/functions/data-set.md), [`data.insert`](../reference/functions/data-insert.md) |
| Replace icons, textures or models | [`data.overlay`](../reference/functions/data-overlay.md) |
| Change the game's own windows | [`data.set`](../reference/functions/data-set.md) or [`data.overlay`](../reference/functions/data-overlay.md) with `.win` files |

## Interface and tools

| I want to | Start with | Status |
| --- | --- | --- |
| Show a window with text, buttons and settings | [Windows and apps](../recipes/lua-apps.md) | Stable |
| Show information on the screen without a window | [`ui.overlay`](../reference/functions/ui-overlay.md), [`ui.notify`](../reference/functions/ui-notify.md) | Stable |
| Add a notice to the game's own alert list | [`ui.alert`](../reference/functions/ui-alert.md) | Experimental |
| Add tools and buttons to the build bar of the game | [`tools.add`](../reference/functions/tools-add.md) | Experimental |
| Add rows, buttons and checkboxes to a window of the game | [`ui.add_rows`](../reference/functions/ui-add_rows.md) | Experimental |
| Show a window that looks like the game's own | [`ui.native`](../reference/functions/ui-native.md) | Experimental |
| Add an entry to the Mods window or the game desktop | [`ui.app`](../reference/functions/ui-app.md) | Experimental |
| React to a key | [`input.bind`](../reference/functions/input-bind.md) | Stable |
| Move the camera | [`camera.focus`](../reference/functions/camera-focus.md) | Stable |
| Pause the game or change its speed | [`time.set`](../reference/functions/time-set.md) | Stable, singleplayer |
| Run something later or every few seconds | [`timer`](../reference/index.md#mt2-timer), [`task`](../reference/index.md#mt2-task) | Stable |
| Add a command to the console | [`commands.add`](../reference/functions/commands-add.md) | Stable |
| Work together with another mod | [`mods.call`](../reference/functions/mods-call.md), [`events.emit`](../reference/functions/events-emit.md) | Stable |
| Save settings and data for my mod | [Settings and storage](config-storage.md) | Stable |

## The world

| I want to | Start with | Status |
| --- | --- | --- |
| Place, move or remove a building or an object | [`actions.place`](../reference/functions/actions-place.md) | Stable, singleplayer |
| Add my own 3D model as scenery | [Import a 3D model](scenery.md) | Stable |
| Paint, group or move scenery in bulk | [`scenery`](../reference/index.md#mt2-scenery) | Experimental, singleplayer |
| Raise the ground or paint terrain | [`terrain`](../reference/index.md#mt2-terrain) | Experimental, singleplayer |
| Buy regions or change their name, light, sky and weather | [`regions`](../reference/index.md#mt2-regions) | Experimental, singleplayer |
| Build roads, passes and walls | [`paths`](../reference/index.md#mt2-paths), [`walls`](../reference/index.md#mt2-walls) | Experimental, singleplayer |
| Edit buildings made of blocks | [`modular`](../reference/index.md#mt2-modular) | Experimental, singleplayer |

## Monsters, NPCs, quests and dungeons

| I want to | Start with | Status |
| --- | --- | --- |
| Create a monster, NPC or class, or change its stats, look and abilities | [`characters`](../reference/index.md#mt2-characters) | Experimental, singleplayer |
| Place monsters and bosses, or change monster zones | [`monsters`](../reference/index.md#mt2-monsters), [`actors`](../reference/index.md#mt2-actors) | Experimental, singleplayer |
| Place, rename or move NPCs | [`npcs`](../reference/index.md#mt2-npcs) | Experimental, singleplayer |
| Create quests or change their goals and rewards | [`quests`](../reference/index.md#mt2-quests) | Experimental, singleplayer |
| Change a dungeon: cells, themes, light, doors, treasures, monsters | [`dungeons`](../reference/index.md#mt2-dungeons) | Experimental, singleplayer |

## Running the MMO

| I want to | Start with | Status |
| --- | --- | --- |
| Show cash, income, ratings or subscribers | [Read the world](../recipes/world-queries.md) | Stable and experimental |
| Change prices, loans, staff, rules, marketing or releases | [`management`](../reference/index.md#mt2-management) | Experimental, singleplayer |
| Control developers and research | [`development`](../reference/index.md#mt2-development), [`projects`](../reference/index.md#mt2-projects) | Experimental, singleplayer |
| Build the server network | [`network`](../reference/index.md#mt2-network) | Experimental, singleplayer |

## What does not work yet

- **Hook any game function from Lua.** Lua can hook three targets, see [Hook a game function](../experimental/patches.md). A [C++ plugin](../experimental/index.md) reaches more.
- **Animated models.** Imported models are static scenery. They have no function in the game, such as a shop.
- **Playing sounds and music.** There is no function for it.
- **Internet access from Lua**, and files outside the mod folder. A C++ plugin can use both.
- **Changes to the running world in co-op from Lua.** A mod needs its own multiplayer support for that.
- **C# mods.**

Missing something? Ask for it at [support.doodesch.de/modframework](https://support.doodesch.de/modframework).
