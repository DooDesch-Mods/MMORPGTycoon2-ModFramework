---
title: Events and shortcuts
---

# Events and shortcuts

## Events

`mt2.events.on` runs your function when something happens. Subscribe once, at the top of `main.lua`.

```lua
mt2.events.on("world_ready", function(event)
    mt2.log.info("World: " .. event.name)
end)
```

| Event | Runs when |
| --- | --- |
| `start`, `stop` | your mod starts, or is switched off or reloaded |
| `world_ready`, `world_leave` | a world was loaded, or is being closed |
| `saved` | the game was saved |
| `day_started` | a new in-game day begins |
| `config_changed` | the player changes a setting of your mod |
| `update` | on every game update |
| `render` | on every frame, for drawing |
| `object_changed` | something was placed, moved or removed |
| `action_completed` | a world change finished |

The fields of each event are listed in the [reference](../reference/events.md).

`mt2.events.on` returns a number. Pass it to `mt2.events.off` to stop listening. You do not have to clean up when the mod is reloaded.

## Events of mods

A mod can send its own events. The name starts with the mod ID and a colon:

```lua
mt2.events.emit("yourname.hello:opened", {count = 1})
```

Other mods listen with `mt2.events.on("yourname.hello:opened", ...)`. To ask another mod for something and get an answer, use [`mods.export`](../reference/functions/mods-export.md) and [`mods.call`](../reference/functions/mods-call.md).

## Shortcuts

```lua
mt2.input.bind("show_message", "Ctrl+F9", function()
    mt2.log.info("Ctrl+F9 pressed")
end)
```

- The capability is `input`.
- Keys are `A` to `Z`, `0` to `9`, `F1` to `F24`, `Num0` to `Num9` and names such as `Space`, `Enter`, `Tab`, `Up`, `PageUp` or `Delete`. `Ctrl+`, `Shift+` and `Alt+` go in front.
- The shortcut runs only with exactly these modifiers. `F9` does not run while Ctrl is held.
- F10 belongs to the Mods window. If another mod uses a shortcut already, your mod does not start and the message names the other mod.
- Shortcuts pause while the Mods window is open. While the player types in a mod window, only F1 to F12 work.
- [`input.down`](../reference/functions/input-down.md) tells whether a key is held right now.

## Keep `update` and `render` small

Both run many times per second. Collect data with a timer instead of reading the world on every call, see [Do something once a second](cookbook.md#do-something-once-a-second).
