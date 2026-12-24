---
title: Gameplay functions
---

# Gameplay functions

Most of the functions in the [API reference](../reference/index.md) are marked *Experimental*. They reach deep into the game: characters, monsters, quests, dungeons, terrain, buildings and management. They need Framework 0.3.0 or newer.

- **They can change.** A later version may rename a function or change its result. Test your mod after a Framework update.
- **They fit one game build.** After a game update, a function whose game code changed is refused with `GAMEPLAY_CODE` until the Framework is updated.
- **They do not work while a window is drawn.** Call them in a task, a timer, `world_ready` or a shortcut, see [Which call goes where](../guides/how-mods-work.md#which-call-goes-where).
- **World changes work in singleplayer only.** Reading also works in co-op.

Work on a copy of your save while you develop a mod that changes the world.

## Start here

| I want to | Page |
| --- | --- |
| Find the right function | [What you can mod](../guides/what-you-can-mod.md) |
| Read data | [Read the world](../recipes/world-queries.md) |
| Change something and check the result | [Change the world](../guides/world-actions.md) |
| Copy a working mod | [Cookbook](../guides/cookbook.md) |

## Which functions does this version have?

`mt2.experimental.operations()` lists them in the running game, and `examples/gameplay` shows that list in a window. The same list as a file for tools is [gameplay.json](../public/api/experimental/gameplay.json).
