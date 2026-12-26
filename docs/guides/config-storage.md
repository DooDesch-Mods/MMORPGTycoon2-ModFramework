---
title: Settings and storage
---

# Settings and storage

Use **settings** for values the player should change, and **storage** for data your mod remembers.

## Settings

Define a setting at the top of `main.lua`. It appears in the Mods window, and the Framework saves what the player enters.

```lua
mt2.config.define("greeting", {
    type = "string", default = "Hello, MT2!", label = "Greeting"
})
mt2.config.define("lines", {
    type = "integer", default = 1, label = "Lines", min = 1, max = 10
})

mt2.ui.window("My greeting", function()
    for _ = 1, mt2.config.get("lines") do
        mt2.ui.text(mt2.config.get("greeting"))
    end
end)
```

`define` returns the current value. `type` is `"boolean"`, `"integer"`, `"number"` or `"string"`. More fields help the player:

```lua
mt2.config.define("difficulty", {
    type = "string", default = "normal", options = {"easy", "normal", "hard"},
    label = "Difficulty", description = "Counts for new quests only.", group = "Quests"
})

mt2.events.on("config_changed", function(event)
    mt2.log.info(event.key .. " is now " .. tostring(event.value))
end)
```

| Setting | What the player sees |
| --- | --- |
| `boolean` | A checkbox |
| Number with `min` and `max` | A slider. `step` sets its steps, for example `0.25` |
| Number without limits, or text | A field to type in |
| `options` | A button for each choice, or arrows when they need more room |

Settings appear in the order you define them. Settings with the same `group` share a heading, and `description` stands under the setting. Framework 0.10.0 and later show `group` and `step`; earlier versions ignore them, so your mod still works there.

`config_changed` runs when the player changes a setting. Settings need no capability. The window in the first example needs `ui`.

## Data for all worlds

```lua
mt2.events.on("start", function()
    local starts = mt2.storage.get("starts", 0)
    mt2.storage.set("starts", starts + 1)
end)
```

The second value of `get` is returned when nothing is stored yet. You can store text, numbers, booleans and tables of these. [`storage.keys`](../reference/functions/storage-keys.md) lists what is stored, and [`storage.remove`](../reference/functions/storage-remove.md) deletes a value.

## Data for one world

Add `"world"` to store data in the loaded world. It is kept only when the player saves the game, just like the world itself.

```lua
mt2.events.on("world_ready", function()
    local visits = mt2.storage.get("visits", 0, "world")
    mt2.storage.set("visits", visits + 1, "world")
end)
```

## Remember a building

Handles stop working when the world is closed. `objects.persist` gives you an ID that still works after loading:

```lua
-- when the player picks a building
local selected = mt2.objects.selected()
if selected then
    mt2.storage.set("home", mt2.objects.persist(selected.handle), "world")
end

-- after loading
mt2.events.on("world_ready", function()
    local id = mt2.storage.get("home", nil, "world")
    if not id then return end
    local ok, building = pcall(mt2.objects.resolve, id)
    if not ok then mt2.log.warn("The building is gone: " .. building) end
end)
```

This works for buildings in the overworld and needs the capability `objects.read`.

## Files in your mod

Longer lists, such as names or texts, fit better into a file. `mt2.files.json` reads a JSON file from your mod folder, and `mt2.files.text` any other text:

<<< ../../examples/files/main.lua{lua}

Mods cannot write files. Use the storage for data that changes.

Complete mods: `examples/config`, `examples/storage` and `examples/objects`.
