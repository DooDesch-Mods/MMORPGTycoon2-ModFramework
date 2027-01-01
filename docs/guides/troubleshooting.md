---
title: Troubleshooting
---

# Troubleshooting

Open **Mods** with F10 and select your mod. If it was switched off, the reason is shown there with file and line.

## Where the log is

| File | Contents |
| --- | --- |
| `<profile>/logs/framework.jsonl` | Messages of the Framework and all mods, including `print` and `mt2.log` |
| `<profile>/bootstrap.jsonl` | The start of the Framework. Look here if nothing loads at all. |
| `<profile>/data/<mod-id>/config.json` | Saved settings of a mod |
| `<profile>/data/<mod-id>/profile.json` | Saved data of a mod |

With Vortex, the profile is `mt2fw-profile` in the game folder. Otherwise it is the folder you chose in the helper. `mt2fw doctor` checks the game and the profile.

## Try code without a mod

Open **Mods**, then the developer tools. The Lua console runs code such as `mt2.management.fees()` and shows the result. `/help` lists the commands of all mods.

## My mod does not show up

1. The folder must be `<profile>/mods/<mod-id>/` with `mod.json` directly inside.
2. Run `mt2fw check <folder>`. It names mistakes in `mod.json` and missing files.
3. In a co-op session, only mods with `"multiplayer": "local"` or `"shared"` run.
4. If **Mods** does not open at all, read `bootstrap.jsonl`. On Linux, check the [launch option](linux.md#set-up-steam) first.

## Error messages

| Message | Cause and fix |
| --- | --- |
| `Missing capability: world.read` | Add the named capability to `capabilities` in `mod.json` and restart the game. |
| `Game and UI operations belong in event callbacks` | The call is at the top of `main.lua` or in `start`. Move it to `world_ready` or later. |
| `UI calls belong in ui.window/render callbacks` | A widget was drawn outside a window. Call it inside the function you pass to `ui.window`. |
| `Gameplay queries and actions belong in game-thread callbacks, not render callbacks` | The call is inside a window. Start a task with `mt2.task.run` and call `mt2.task.wait()` first, see [Which call goes where](how-mods-work.md#which-call-goes-where). |
| `Gameplay query requires a loaded world` | Check `mt2.world.status().loaded` first. |
| `Object handle belongs to another world epoch` | The handle comes from a world that was closed. Get it again in `world_ready`. |
| `Pending action budget exceeded (64)` | Too many changes at once. Start the next one when the last one is done. |
| `Trusted Multiplayer provider ... patch mutation denied` | Mods cannot change the world in co-op. |
| `Action owner was disabled or replaced before execution` | The mod was reloaded while a change was waiting. Nothing was changed. |
| `Manifest changed; restart required` | `mod.json` changed. Restart the game instead of reloading. |
| `Selector matched nothing: ...` | The value does not exist in this file. Check the spelling with `mt2.data.read`, see [Name a value](change-game-values.md#name-a-value). |
| `Game data file not found: ...` | Check the path with `mt2.data.list`. |
| `The game reads its data once at startup. ...` | Call `mt2.data.set` at the top of `main.lua`, not in an event. |
| `A local mod may change pictures, materials, windows and translations only` | Set `"multiplayer": "shared"` in `mod.json`. |
| `Native, content and data mods require restart` | Restart the game instead of reloading. |
| `Shortcut already belongs to ...` | Choose another key. |
| `Unknown key in shortcut: ...` | See the key names under [Shortcuts](events-input.md#shortcuts). |
| `Waiting works only inside mt2.task.run` | Call `task.wait` inside a function you started with `task.run`. |
| `Lua arrays must have contiguous positive integer keys` | A list you pass has a gap. Remove entries with `table.remove`, not with `= nil`. |
| `Mixed arrays and object keys are unsupported` | A table you pass has list entries and named fields. Use one of the two. |
| `require expects a local dotted module name` | Write `require("lib.prices")`, without `.lua` and slashes. |

## Error codes of gameplay functions

The `cause` of a refused change can start with a code.

| Code | Meaning |
| --- | --- |
| `GAMEPLAY_ARGUMENTS` | An argument is missing, has the wrong type or is out of range. |
| `GAMEPLAY_OPERATION` | This Framework version does not have the function. |
| `GAMEPLAY_WORLD` | No world is loaded, or the wrong one. |
| `GAMEPLAY_BUSY` | The game is saving, loading or in the middle of an edit. Try again later. |
| `GAMEPLAY_HANDLE` | The object was deleted, belongs to another world or is of another type. |
| `GAMEPLAY_CODE` | The game was updated and this function does not fit the new build yet. |
| `GAMEPLAY_THREAD` | The call came from the wrong place. Use an event such as `update`. |
| `GAMEPLAY_READ`, `GAMEPLAY_STRING`, `GAMEPLAY_SINGLETON`, `GAMEPLAY_RESOLVER` | The Framework could not read the game data. Please [report it](https://support.doodesch.de/modframework). |
| `PATCH_...` | See [Hook a game function](../experimental/patches.md#errors). |

## After a game update

The Framework still starts on a new game build. Functions whose game code changed stay off and report `GAMEPLAY_CODE` until a Framework update supports the build. The supported build is on the [compatibility page](../compatibility.md).

## Still stuck?

Ask at [support.doodesch.de/modframework](https://support.doodesch.de/modframework). Add the lines from `framework.jsonl` and your `main.lua`.
