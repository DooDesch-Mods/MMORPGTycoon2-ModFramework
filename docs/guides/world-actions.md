---
title: Change the world
---

# Change the world

This page is about changes while the player plays, for example a price, a quest or a new building in the world. To change a value of the game for all worlds, see [Change game values](change-game-values.md).

Functions that change the world do not finish at once. They return an *action*, and the game carries out the change on its next update. Inside a task, `mt2.task.wait_action` waits for the result:

```lua
mt2.task.run(function()
    local action = mt2.task.wait_action(mt2.management.set_fees(40, 12))
    if action.status == "confirmed" then
        mt2.log.info("New prices")
    else
        mt2.log.warn(action.cause)
    end
end)
```

The mod needs `objects.write` in `mod.json`, and `multiplayer` must be `singleplayer` or `shared`.

## A complete mod

This mod shows both prices and changes them with buttons:

<<< ../../examples/price-panel/main.lua{lua}

## Did it work?

Look at `status`:

| Status | Meaning | What to do |
| --- | --- | --- |
| `confirmed` | It worked. | Read `action.result`, or `action.object` for `mt2.actions`. |
| `rejected` | Nothing was changed. | Show or log `action.cause`. |
| `unknown` | The game started the change, but the result could not be checked. | Read the world again to see what happened. |

Do not repeat an `unknown` change automatically, because it may have worked already. The player would pay twice.

## When a call fails at once

Some mistakes raise an error before an action exists: a wrong argument, a missing capability, no loaded world, or more than 64 waiting changes. An error you do not catch switches your mod off, so use `pcall` when the player can cause it:

```lua
local ok, action = pcall(mt2.npcs.rename, npc.handle, name)
if not ok then
    mt2.log.warn(action) -- the error message
    return
end
```

## Many changes

Start a change, wait for it, then start the next one. A loop in a task does exactly that, see the [quest rewards example](cookbook.md#change-many-things-one-after-the-other). Check `mt2.world.status().loaded` in the loop, because the player can close the world in the meantime.

## Without a task

The `action_completed` event reports the end of every change, also those of other mods. Compare the `id`:

```lua
local pending = mt2.management.hire_gm().id

mt2.events.on("action_completed", function(action)
    if action.id == pending then mt2.log.info(action.status) end
end)
```

## Money and undo

Most functions work like the tool in the game. They charge the normal price and fail if the player cannot pay. Many changes also land in the game's undo list. The page of each function says so when it is different.

## In co-op

World changes from Lua are refused in a co-op session. Set `"multiplayer": "local"` for a mod that only shows something, and keep changes for singleplayer.
