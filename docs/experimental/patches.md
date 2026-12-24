---
title: Hook a game function
---

# Hook a game function

`mt2.patches.add` runs your code before or after a function of the game, like a prefix or postfix in Harmony. It is experimental and needs Framework 0.2.0 or newer. Several mods can hook the same function.

## What you can hook

| Target | Runs around | You can | Capability |
| --- | --- | --- | --- |
| `game.update` | every update of the game | observe | `world.read` |
| `objects.create` | the creation of an object | observe | `world.read` |
| `api.time.set` | calls of `mt2.time.set` by mods | observe, or change `paused` and `speed` | `world.read`, or `time.write` to change |

`api.time.set` does not see the speed buttons of the game itself. `mt2.patches.targets()` returns the list of the running version.

Looking for something else? Many things have an [event](../reference/events.md), such as `object_changed`, and many values can be [changed at startup](../guides/change-game-values.md). A [C++ plugin](index.md) can hook more.

## Observe

This mod counts created objects:

<<< ../../examples/patch-observer/main.lua{lua}

- `before` runs before the game function, `after` when it is done. You need at least one of them.
- An observer returns nothing. Changing the table you receive has no effect on the game.
- An `after` call with `result_available` means the game returned an object. It does not say which one.

## Change a value

With `mode = "modify"`, `before` can return new values. This mod limits the speed that mods can set to 2:

<<< ../../examples/time-policy/main.lua{lua}

Return only the fields you want to change. Only one mod at a time can change a target.

You cannot call functions that change the world inside a patch. Start a task and call `mt2.task.wait()` first.

## Order

Patches run by `priority`, highest first. `after` functions run in the reverse order. To run before or after a certain patch of another mod, name it as `mod-id:patch-id`:

```lua
mt2.patches.add({
    id = "count", target = "objects.create",
    after = {"example.patch-observer:count"}
}, {
    before = function(call) mt2.log.debug("Second") end
})
```

`mt2.patches.status()` shows the final order and the last error of each patch.

## Errors

An error in your function switches your mod off. The original game function still runs, and other mods are not affected.

| Message | Meaning |
| --- | --- |
| `PATCH_TARGET: unknown target ...` | The target does not exist. Check the spelling. |
| `PATCH_READ_ONLY: ... supports observe only` | This target cannot be changed. Remove `mode = "modify"`. |
| `PATCH_READ_ONLY: observe callback must return nil` | Remove the return value. |
| `PATCH_READ_ONLY: patch callbacks cannot call shared-world write APIs; ...` | Move the world change into a task that waits first. |
| `PATCH_VALUES: ...` | A returned value has the wrong type or range. |
| `PATCH_WRITER_CONFLICT: ...` | Another mod already changes this target. The message names it. |
| `PATCH_CALLBACK: ...` | The second argument needs a function named `before` or `after`. |
| `PATCH_NOT_FOUND` | `patches.remove` got an ID that is not yours. |
| `PATCH_AUTHORITY_UNKNOWN: ...`, `... patch mutation denied` | The game speed cannot be changed from Lua in a co-op session. |

The [machine contract](../public/api/experimental/patches.json) describes all fields. For C++, start with `examples/native-patches`:

<<< ../../examples/native-patches/plugin.cpp{cpp}

A C++ plugin must keep its functions and data alive until the patch is retired with the result `OK`. `BUSY` means a call is still running.
