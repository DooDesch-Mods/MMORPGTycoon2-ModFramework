---
title: Cookbook
---

# Cookbook

Short, complete mods for common tasks. Each one is a folder under [`examples`](https://github.com/DooDesch-Mods/MMORPGTycoon2-ModFramework/tree/main/examples) in the SDK. Copy the folder into the `mods` folder of your profile, change the `id` in `mod.json` and start the game.

## Change a value of the game

One line, no window and no events. Developers get half the salary:

```lua
mt2.data.set("businessconfig.vrt", "mmoBusinessConfig/devSalary", 250)
```

Capability: `data`. The change counts after a restart of the game. [Change game values](change-game-values.md) shows what else you can change this way.

## Do something when a key is pressed

F9 switches between normal and fast speed. The fast speed is a setting in the Mods window.

<<< ../../examples/speed-key/main.lua{lua}

Capabilities: `input`, `world.read`, `time.write`. Shortcuts such as `"Ctrl+Shift+P"` work too, see [Events and shortcuts](events-input.md#shortcuts).

## Change every monster zone at once

F9 brings all dead monsters back and shows how many.

<<< ../../examples/monster-respawn/main.lua{lua}

Capabilities: `ui`, `input`, `world.read`, `objects.write`.

## Change many things one after the other

A button raises the gold of every quest to a minimum. The mod starts the next change when the last one is done and shows the progress.

<<< ../../examples/quest-rewards/main.lua{lua}

Capabilities: `ui`, `world.read`, `objects.write`.

## Place a building where the camera looks

```lua
mt2.input.bind("place_tent", "F9", function()
    if not mt2.world.status().loaded then return end
    local camera = mt2.camera.get()
    mt2.actions.place("mt2:Scenery/circustent", camera.focus_x, camera.focus_y, camera.focus_z)
end)
```

Capabilities: `input`, `world.read`, `camera`, `objects.write`.

The first part of the name is `mt2:Type/Variant`. To find the name of something, place it in the game, select it and print it:

```lua
mt2.input.bind("show_name", "F8", function()
    local selected = mt2.world.status().loaded and mt2.objects.selected()
    if not selected then return end
    local building = mt2.objects.building(selected.handle)
    mt2.log.info("mt2:" .. building.type .. "/" .. building.variant)
end)
```

Capabilities: `input`, `world.read`, `objects.read`.

## Remember something per world

```lua
mt2.events.on("world_ready", function()
    local visits = mt2.storage.get("visits", 0, "world") + 1
    mt2.storage.set("visits", visits, "world")
    mt2.log.info("Visit number " .. visits)
end)
```

The number is kept when the player saves the game. More under [Settings and storage](config-storage.md).

## Do something once a second

```lua
local cash

mt2.timer.every(1, function()
    cash = mt2.world.status().loaded and mt2.world.simulation().cash
end)

mt2.ui.overlay("top_right", function()
    if cash then mt2.ui.text("Cash: " .. cash) end
end)
```

Capabilities: `ui`, `world.read`.

## Add a row to a window of the game

Show a status line and a button where the player already looks, and open your own window from there:

<<< ../../examples/window-rows/main.lua{lua}

Capability: `ui`. Needs Framework 0.8.0 and `"api_version": "1.5.0"`.

- `npc.quests` is the quest tab of a quest giver, `zone.general` the first tab of a monster zone.
- A mod can add three rows to a place, all mods together five. The window grows, so nothing of the game moves out of view.
- `uid` names the selected quest giver or zone.
- Restart the game after you change the rows themselves. Texts, clicks and all other code reload as usual.

## Add a tool to the build bar

The player picks your tool like every other one: the circle follows the mouse, a click places something, a right click puts the tool away, and the demolition tool removes what you placed.

<<< ../../examples/build-tool/main.lua{lua}

Capabilities: `ui` and `world.read`. Needs Framework 0.9.0 and `"api_version": "1.6.0"`.

- Name the tab where players look for the tool: `Interact`, `Terrain`, `Scenery`, `Buildings`, `Paths`, `NPCs`, `Grid` or `Network`. Without a free place there it goes to the tab "Mods".
- Give variants of one thing as `choices`, not as many tools. The game shows them above the bar while the tool is in hand.
- `type = "button"` makes a button that acts at once, for example to open your window.
- Leave `radius` out to draw your own marker at the place from `mt2.tools.state`.
- In co-op only the player who clicked gets the event. Your mod shares the result.
- A C++ mod sends `tools.add`, `tools.state`, `tools.update` and `tools.things` as requests and subscribes to the event `tool`. `tools.update` takes the values in `changes`.

## Add a command for testing

Open the developer tools in the Mods window and type `/speed 5`:

```lua
mt2.commands.add("speed", "Sets the game speed: /speed NUMBER", function(value)
    mt2.time.set(false, tonumber(value) or 1)
    return "Speed: " .. (value or "1")
end)
```

Capability: `time.write`.

## More complete mods

| Folder | Shows |
| --- | --- |
| `data` | Changed game values with a setting |
| `tasks` | Timers, tasks and a new in-game day |
| `widgets` | Every widget of `ui.window`, an alert, an overlay and a shortcut with Ctrl and Shift |
| `mods` | Functions and events for other mods, and a console command |
| `files` | A JSON file in the mod folder |
| `price-panel` | Buttons that change prices, explained in [Change the world](world-actions.md) |
| `build-tool` | A tool in the build bar with two choices |
| `window-rows` | Own rows in the quest tab of a quest giver |
| `native-app` | A window in the style of the game |
| `document-app` | A searchable list with a detail view |
| `world-dashboard` | Cash, subscribers and the selected building |
| `terrain-reader` | Ground height at the camera |
| `patch-observer` | Code that runs after an object is created |
| `content` | A mod with its own 3D model |
