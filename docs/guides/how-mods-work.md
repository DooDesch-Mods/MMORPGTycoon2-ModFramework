---
title: How mods work
---

# How mods work

The Framework loads your mod when the game starts, tells it what happens in the game and gives it functions to read and change the world. If you know BepInEx, MelonLoader or UE4SS, the [comparison](#coming-from-another-mod-loader) at the end shows what is called what here.

## The parts of a mod

```text
yourname.hello/
  mod.json     name, version and what the mod is allowed to do
  main.lua     your code
  assets/      images and models, if you have any
```

`mod.json` lists the parts of the game your mod uses, its *capabilities*:

```json
{
  "id": "yourname.hello",
  "name": "Hello",
  "version": "1.0.0",
  "api_version": "1.0.0",
  "type": "lua",
  "entry": "main.lua",
  "capabilities": ["ui", "world.read"],
  "multiplayer": "local"
}
```

Every page in the [API reference](../reference/index.md) names the capability a function needs. All fields are described under [mod.json](../reference/manifests.md).

## From start to finish

1. The game starts and runs `main.lua` once from top to bottom. Define settings, shortcuts, windows and events here.
2. The `start` event runs.
3. The player loads a world. `world_ready` runs, and from now on you can read and change the world.
4. While the game runs, `update` runs on every game update and `render` on every frame.
5. The player leaves the world. `world_leave` runs, and all handles from this world stop working.

```lua
local day

mt2.events.on("world_ready", function()
    day = mt2.time.get().day
end)

mt2.events.on("world_leave", function()
    day = nil
end)

mt2.ui.window("Today", function()
    mt2.ui.text(day and "Loaded on day " .. day or "Load a world.")
end)
```

All events are listed under [Events](../reference/events.md).

## Which call goes where

Most errors of a first mod come from a call in the wrong place.

| Place | Works | Does not work |
| --- | --- | --- |
| Top of `main.lua`, `start` | game values (`data`), settings, profile storage, files, timers, tasks, log, `input.bind`, `events.on`, `ui.window`, `patches.add`, `content.register` | everything that needs a world |
| `world_ready`, `update`, shortcuts, timers, tasks | everything that reads or changes the world | drawing, changing game values |
| Inside `ui.window` or `render` | drawing, `world.status`, `time`, `camera`, `objects`, `actions` | all experimental gameplay functions, such as `management`, `npcs` or `dungeons` |

So a button cannot call an experimental gameplay function directly. Start a task and wait once, then the rest runs in the next game update:

```lua
local function hire()
    mt2.task.wait()
    local action = mt2.task.wait_action(mt2.management.hire_gm())
    mt2.ui.notify(action.status == "confirmed" and "Hired." or action.cause)
end

mt2.ui.window("Staff", function()
    if mt2.ui.button("Hire a Game Master") then mt2.task.run(hire) end
end)
```

## Handles

A handle points to one thing in the world, for example an NPC. List functions return handles, and other functions take them:

```lua
for _, npc in ipairs(mt2.npcs.list()) do
    mt2.log.info(npc.name)
    -- mt2.npcs.rename(npc.handle, "New name")
end
```

- A handle works until the world is closed or the thing is removed. Do not save it.
- Pass it on as it is. Its `uid` is text because Lua numbers cannot hold it exactly.
- To find a building again after loading, use [`objects.persist`](../reference/functions/objects-persist.md).

## Changing the world

There are two ways:

- **Game values**, such as the cost of a building, are changed once at startup and count for every world. See [Change game values](change-game-values.md).
- **The running world**, such as the reward of one quest, is changed while the player plays. These functions return at once, and the change follows on the next game update. `mt2.task.wait_action` waits for the result. See [Change the world](world-actions.md).

## Timers and tasks

`mt2.timer.after` and `mt2.timer.every` run a function later or repeatedly. A task is a function that can wait in the middle, while the game continues:

```lua
mt2.task.run(function()
    local world = mt2.task.wait_event("world_ready")
    mt2.task.wait(30)
    mt2.ui.notify(world.name .. " has been running for 30 seconds")
end)
```

Both count real seconds, also while the game is paused.

## Errors and reloading

- An error in one of your functions switches your mod off, together with mods that depend on it. The message is shown in **Mods** and in the [log](troubleshooting.md#where-the-log-is).
- Wrap calls that can fail in `pcall`, for example when the player may have deleted the object.
- **Reload Lua** in **Mods** loads your changed code without a restart. If the new code has an error, the old version keeps running.
- Reloading does not undo changes your mod made in the world.
- Changes in `mod.json`, game values, 3D models and C++ plugins need a restart of the game.

## The Lua environment

Mods run Lua 5.4.

| Available | Not available |
| --- | --- |
| `table`, `string`, `math`, `utf8`, `coroutine`, `pcall`, `pairs`, `print` and the other basic functions | `io`, `os`, `debug`, `package`, `load`, `loadfile`, `dofile` |

- `print` writes to the Framework log, like `mt2.log.info`.
- `require("lib.prices")` loads `lib/prices.lua` from your mod folder. Other folders and DLLs cannot be loaded.
- [`files.text`](../reference/functions/files-text.md) and [`files.json`](../reference/functions/files-json.md) read files from your mod folder.
- Tables you pass to a function are either a list or a table with names, not both. Functions cannot be passed inside them, except the callbacks of `patches.add`.
- The developer tools in the Mods window have a Lua console. Type code such as `mt2.world.status()` to try it, or `/help` for the commands of all mods.

Editor completion works out of the box: `mt2fw new` puts the type file `.mt2fw/mt2.lua` into your mod.

## Limits

| What | Limit |
| --- | --- |
| Memory per mod | 64 MiB |
| Work per call of one of your functions | 1,000,000 Lua instructions |
| World changes waiting at the same time | 64 |
| Results of one `objects.list` call | 128 |
| Saved data per mod | 1 MiB for the profile and 1 MiB per world |
| Lua file | 1 MiB |
| Mod folder | 4096 files, 512 MiB |

Reading the whole world on every frame costs frames. Read once in `world_ready` or once a second with `mt2.timer.every`, and keep the result in a variable. The [Profiler](profiling.md) shows what your mod costs.

## Co-op

`multiplayer` in `mod.json` decides whether your mod runs in a co-op session. A world you play alone counts as singleplayer, also while the Multiplayer mod is active.

| Value | Runs in co-op | Can change the world |
| --- | --- | --- |
| `singleplayer` (default) | No | In singleplayer |
| `local` | Yes, only for the player who has it | No |
| `shared` | Yes, every player needs the same version and settings | In singleplayer |

Use `local` for windows, overviews and shortcuts, and `shared` for changed [game values](change-game-values.md#in-co-op).

## Coming from another mod loader

| BepInEx, MelonLoader, UE4SS | MT2 Mod Framework |
| --- | --- |
| Plugin class or Lua mod folder | Folder with `mod.json` and `main.lua`, or a C++ DLL |
| Harmony patch, `RegisterHook` | [`patches.add`](../experimental/patches.md) for three game functions, [events](../reference/events.md) for the rest |
| Reflection, object dumper | Not available: the game is native C++. Use the functions in the [API reference](../reference/index.md). |
| Asset replacement | [`data.overlay`](../reference/functions/data-overlay.md), and [`data.set`](../reference/functions/data-set.md) for single values |
| Coroutine, `ExecuteWithDelay` | [`task`](../reference/index.md#mt2-task), [`timer`](../reference/index.md#mt2-timer) |
| `ConfigEntry`, preferences | [`config.define`](../reference/functions/config-define.md), shown in the Mods window |
| Console and `LogOutput.log` | Lua console in the developer tools, `logs/framework.jsonl` in the profile |
| Hot reload | **Reload Lua** in the Mods window |
| `plugins` or `Mods` folder | `mods` folder in the profile |
