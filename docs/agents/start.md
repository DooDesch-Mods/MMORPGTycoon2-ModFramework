---
title: Build a mod with an AI agent
---

# Build a mod with an AI agent

Coding agents can write mods for this Framework. Give them the right files, because they do not know the API.

## What to give your agent

- A mod created with `mt2fw new`. It contains `AGENTS.md` with the rules, `.mt2fw/mt2.lua` with all function types and `.mt2fw/api.json` with the full contract. This works offline.
- Or the link to [llms.txt](../public/llms.txt), an index of these docs as Markdown. Every page exists as `.md` under the same address.

## Rules for the agent

1. Read [How mods work](../guides/how-mods-work.md) first, above all [Which call goes where](../guides/how-mods-work.md#which-call-goes-where).
2. Use only functions from the [API reference](../reference/index.md) or the [machine contract](../public/api/1.4.0/api.json). Do not guess names.
3. Declare every capability in `mod.json`. Set `api_version` to the oldest Lua API that has every function you call. The current one is **1.4.0**.
4. Create windows, shortcuts and events once, at the top of `main.lua`.
5. Call experimental gameplay functions in a task, a timer, `world_ready` or a shortcut, never while drawing.
6. To change a value of the game for all worlds, use `mt2.data` at the top of `main.lua`. Read the file first instead of guessing value names.
7. A world change is done when `mt2.task.wait_action` returns `confirmed`. Never repeat an `unknown` one automatically.
8. Keep handles as they are, and get new ones after `world_ready`.
9. No addresses, processes, files or native Lua modules in Lua code.

## Check the result

```powershell
mt2fw check C:/Mods/yourname.hello
```

```powershell
mt2fw pack C:/Mods/yourname.hello C:/Mods/hello-1.0.0.zip
```

`check` finds mistakes in the package and does not run the mod. Whether it does the right thing shows only in the game: load it, reload it after changes and read `logs/framework.jsonl` in the profile.

Working on the Framework itself? See `CLAUDE.md` in the repository and [Build from source](../contributing/build.md).
