# MT2 mod authoring

This is a mod for MMORPG Tycoon 2 and the MT2 Mod Framework. `.mt2fw/mt2.lua` has the types of all functions, `.mt2fw/api.json` the full contract. Use only functions from these files. Guides: https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/llms.txt

- Lua 5.4 without `io`, `os`, `debug`, `package` and `load`. `require("lib.name")` loads `lib/name.lua` from this folder.
- `mod.json`: list every capability the code uses. Set `api_version` to the oldest Lua API that has every function you call; the current one is `1.4.0`. Changes in this file need a restart of the game.
- `multiplayer`: `local` for mods that only read or show something, they also run in co-op. Mods that change the world use `singleplayer`, mods that change game values use `shared`.
- Top of `main.lua` and `start`: only game values (`mt2.data`), settings, profile storage, files, timers, tasks, log, shortcuts, events, `mt2.ui.window`, patches and content. Everything that needs a world goes into `world_ready` or later.
- Drawing belongs into `mt2.ui.window` or `render`. `mt2.ui.app`, `mt2.ui.native` and `mt2.ui.document` go directly into `render`, on every frame.
- Experimental gameplay functions (`mt2.npcs`, `mt2.management`, `mt2.dungeons` and others) do not work while drawing. Let a button start `mt2.task.run`, and call `mt2.task.wait()` first in it.
- `mt2.data` changes the game's own files (prices, limits, texts, icons) before the game reads them. Changes need the capability `data` and a restart. Read the file with `mt2.data.read` first; do not guess names.
- World changes return an action. Wait with `mt2.task.wait_action(action)` inside a task, one change after the other. Only `confirmed` means it worked. Never repeat an `unknown` one automatically. At most 64 can wait at the same time.
- Handles are valid until the world is closed. Pass them on unchanged and do not store them. Use `mt2.objects.persist` for buildings.
- An uncaught error switches the mod off. Use `pcall` for calls that can fail because of the player.
- Do not read large lists in every `update` or `render`. Use `mt2.timer.every(1, ...)`.
- Check with `mt2fw check <mod-directory>`, pack with `mt2fw pack <mod-directory> <zip-outside-source>`. Neither runs the mod; say so when nobody has tried it in the game.
- The template code is MIT licensed. Keep the included notice when you share it, and choose a license for your own work.
