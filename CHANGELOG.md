# Changelog

The Vortex extension has its own repository, [MMORPGTycoon2-Vortex](https://github.com/DooDesch-Mods/MMORPGTycoon2-Vortex), and its own changelog. Its releases up to 0.2.0 were published here as `vortex-v*` tags.

## 0.11.3

Runtime 0.11.3 is for game build 26719430. Lua API 1.7.0 and native ABI 1 are unchanged.

### Fixed

- Typing in a text field of a mod no longer moves the camera, for example with W, A, S, D, Q and E in the quest search of Quest Chains.

### Known issues

- The game still reads 49 files before the mods, for example the shaders for `postfx`, `bloom`, `ssao`, `smaa` and `vignette`. Changes to them can have no effect. The log names each one that a mod changed.

## 0.11.2

Runtime 0.11.2 is for game build 26719430. Lua API 1.7.0 and native ABI 1 are unchanged.

### Added

- A [guide for Linux and Steam Deck](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/guides/linux.html). The Framework needs the Windows version of the game through Proton and one Steam launch option.
- `profile` in `mt2fw.json` can be a folder name such as `mt2fw-profile`. The folder is then beside `MT2.exe`.

### Fixed

- Under Proton, the Framework no longer refuses a profile on a separate drive or partition, for example `/home` on the Steam Deck, or behind a link. Before, the game started without mods and without a message.
- Under Proton, the first network call of the game or a mod through the Framework's `WSOCK32.dll` no longer closes the game.

### Known issues

- The game still reads 49 files before the mods, for example the shaders for `postfx`, `bloom`, `ssao`, `smaa` and `vignette`. Changes to them can have no effect. The log names each one that a mod changed.

## 0.11.1

Runtime 0.11.1 is for game build 26719430. Lua API 1.7.0 and native ABI 1 are unchanged.

### Fixed

- In a co-op session, the Mods window says "Paused in co-op" for mods that switched themselves off. Before, it said "On".
- The question after a problem has the blue panel of the other windows, and the texts in the crash window keep a distance from the reports.
- `mt2.actions.place`, `mt2.actions.move` and `mt2.actions.remove` are refused in a co-op session, like all other changes to the world. Before, they changed only the world of one player.

### Known issues

- The game still reads 49 files before the mods, for example the shaders for `postfx`, `bloom`, `ssao`, `smaa` and `vignette`. Changes to them can have no effect. The log names each one that a mod changed.

## 0.11.0

Runtime 0.11.0 is for game build 26719430. Lua API 1.7.0 adds one function, native ABI 1 is unchanged. Existing mods keep working without a change.

### Added

- After a crash, the game asks at the next start whether it may send a crash report to VectorStorm. The Framework adds its own report to that window, and you can read it there first. **Upload** sends both, **Don't Upload** sends none.
- After a mod stopped because of an error, the Framework asks at the next start whether it may send a report. It asks about the same problem once.
- The report has the versions of the Framework, the game and your mods, the reason and the last lines of the logs. It has no save, and folder names, account numbers and addresses are removed. It goes to the developer of the Framework and is deleted after 30 days.
- `mt2.report.problem(reason)` lets a mod note a problem, for example a session that broke off. The player is asked at the next start.

### Known issues

- The game still reads 49 files before the mods, for example the shaders for `postfx`, `bloom`, `ssao`, `smaa` and `vignette`. Changes to them can have no effect. The log names each one that a mod changed.
- In co-op, a very large world can load to the end and then close the session with the message "The shared worlds did not match".

## 0.10.0

Runtime 0.10.0 is for game build 26719430. Lua API 1.6.0 and native ABI 1 are unchanged. Existing mods keep working without a change.

### Changed

- The Mods window is new. The list on the left shows every mod with its picture, its state and a switch. The settings of the selected mod are on the right, with the sliders, checkboxes and sounds of the game. The separate settings window is no longer needed.
- Windows that mods open with `ui.document` have the colors of the game windows. A button with `primary` is green, one with `selected` is orange.
- Settings appear in the order in which the mod defines them.

### Added

- `group` puts settings under a heading, `step` sets the steps of a slider. Older Framework versions ignore both.
- A mod shows its own picture or an icon of the game with `icon` in `mod.json`, for example `"icon": "icon-path"`. Without it, the file `assets/icon.png` is used.

### Known issues

- The game still reads 49 files before the mods, for example the shaders for `postfx`, `bloom`, `ssao`, `smaa` and `vignette`. Changes to them can have no effect. The log names each one that a mod changed.
- In co-op, a very large world can load to the end and then close the session with the message "The shared worlds did not match".

## 0.9.5

Runtime 0.9.5 is for game build 26719430. Lua API 1.6.0 and native ABI 1 are unchanged. Existing mods keep working without a change.

### Fixed

- When a co-op session stops with an error, the window with the buttons "Report a problem" and "Leave" now shows a mouse pointer.
- A graphics error that the game or a mod left behind earlier no longer ends a co-op session. The log names it as a warning.
- When a co-op session stops while the world still loads, its window now reacts to clicks.
- Mods that change the world now also work while the Multiplayer mod is active, as long as you play alone.

### Known issues

- The game still reads 49 files before the mods, for example the shaders for `postfx`, `bloom`, `ssao`, `smaa` and `vignette`. Changes to them can have no effect. The log names each one that a mod changed.
- In co-op, a very large world can load to the end and then close the session with the message "The shared worlds did not match".

## 0.9.4

Runtime 0.9.4 is for game build 26719430. Lua API 1.6.0 and native ABI 1 are unchanged. Existing mods keep working without a change.

### Added

- C++ plugins can hook the creation of a quest and the three functions that write its title. The catalog names are `quest.setup.4dead0`, `quest.title.elite.4de470`, `quest.title.hunt.4de530` and `quest.title.visit.4de590`. One plugin at a time can hold each of them.

### Known issues

- The game still reads 49 files before the mods, for example the shaders for `postfx`, `bloom`, `ssao`, `smaa` and `vignette`. Changes to them can have no effect. The log names each one that a mod changed.
- In co-op, a very large world can load to the end and then close the session with the message "The shared worlds did not match".

## 0.9.3

Runtime 0.9.3 is for game build 26719430. Lua API 1.6.0 and native ABI 1 are unchanged. Existing mods keep working without a change.

### Fixed

- Two games that load the same older world in co-op now start with every subscriber in the same place.
- In co-op, characters see the result of a path search in the same frame on every computer.

### Known issues

- The game still reads 49 files before the mods, for example the shaders for `postfx`, `bloom`, `ssao`, `smaa` and `vignette`. Changes to them can have no effect. The log names each one that a mod changed.
- In co-op, a very large world can load to the end and then close the session with the message "The shared worlds did not match".

## 0.9.2

Runtime 0.9.2 is for game build 26719430. Lua API 1.6.0 and native ABI 1 are unchanged. Existing mods keep working without a change.

### Fixed

- Loading a large older world in co-op no longer stops for ever.
- Two games that load the same world in co-op now work through paths, random numbers and waiting tasks in the same order. The order of paths also applies in singleplayer.
- The tooltip of a mod tool in the build bar shows the icon of the tool. Until now it showed a building.

### Known issues

- The game still reads 49 files before the mods, for example the shaders for `postfx`, `bloom`, `ssao`, `smaa` and `vignette`. Changes to them can have no effect. The log names each one that a mod changed.
- In co-op, a very large world can load to the end and then close the session with the message "The shared worlds did not match".

## 0.9.1

Runtime 0.9.1 is for game build 26719430. Lua API 1.6.0 and native ABI 1 are unchanged. Existing mods keep working without a change.

### Fixed

- The places of mod tools and buttons in the build bar stayed empty in 0.9.0. The game shows only items from its own list `EditInventory.cfg`, and mod tools were missing there. The Framework now adds them to this list.

### Known issues

- The game still reads 49 files before the mods, for example the shaders for `postfx`, `bloom`, `ssao`, `smaa` and `vignette`. Changes to them can have no effect. The log names each one that a mod changed.
- In co-op, loading a medium-sized world can stop at "ShardManager PostLoad" and never finish. Versions 0.7.4 to 0.9.0 have the same problem.

## 0.9.0

Runtime 0.9.0 is for game build 26719430. Lua API 1.6.0 adds the functions below. Native ABI 1 is unchanged, and existing mods keep working without a change.

### Added

- Mods can add tools and buttons to the build bar of the game with `mt2.tools`. A tool goes into the tab where players look for it, for example Terrain or Scenery. If that tab is full, it goes to a new tab "Mods", which exists only while a mod uses it.
- A tool works like the game's own ones: a circle follows the mouse, a click places something, and another tool or a right click puts it away. Up to eight choices, such as kinds of clouds, open above the bar.
- The game's demolition tool can remove what a mod placed. The mod lists its things with `mt2.tools.things`.
- New event `tool`, new example `build-tool` and a new part of the cookbook. C++ mods use the same operations.
- Tools of one player do not affect co-op: they use no shared object numbers and are not part of the comparison between players.

### Known issues

- The game still reads 49 files before the mods, for example the shaders for `postfx`, `bloom`, `ssao`, `smaa` and `vignette`. Changes to them can have no effect. The log names each one that a mod changed.
- In co-op, loading a medium-sized world can stop at "ShardManager PostLoad" and never finish. Versions 0.7.4 to 0.8.5 have the same problem.

## 0.8.5

Runtime 0.8.5 is for game build 26719430. Lua API 1.5.0 and native ABI 1 are unchanged. Existing mods keep working without a change.

### Fixed

- A co-op session no longer ends when a mod removes a player who left from the running session. Versions 0.8.0 to 0.8.4 had this problem.
- Mod settings are saved even if another program, such as a virus scanner, has the file open for a moment. The Framework now tries again for up to 100 ms.

### Known issues

- The game still reads 49 files before the mods, for example the shaders for `postfx`, `bloom`, `ssao`, `smaa` and `vignette`. Changes to them can have no effect. The log names each one that a mod changed.
- In co-op, loading a medium-sized world can stop at "ShardManager PostLoad" and never finish. Versions 0.7.4 to 0.8.4 have the same problem. The fix is planned for the next version.

## 0.8.4

Runtime 0.8.4 is for game build 26719430. Lua API 1.5.0 and native ABI 1 are unchanged. Existing mods keep working without a change.

### Fixed

- Changed shaders for buildings, characters, terrain and water now reach the game at every start. The game reads this data on a second thread, and that thread could be faster than the mods. It then kept its own version, for example of the building shader `tint_f.glsl`. With several mods this happened more often. The thread now waits until the mods are loaded.
- The game now reads `shade_h.glsl` and `shadow_h.glsl` after the mods are loaded, so mods can change them.

### Added

- The log names every changed file that the game still opened before the mods.
- For mod authors: create an empty file `diagnostics/trace-files` in the Framework profile. The next start then writes `diagnostics/files.txt` with every file the game opens, the time, the thread and the archive it came from.

The locked file protection of 0.8.3 is now checked in the running game: a changed value arrived while another program held the file.

### Known issues

- The game still reads 49 files before the mods, for example the shaders for `postfx`, `bloom`, `ssao`, `smaa` and `vignette`. Changes to them can have no effect. The log names each one that a mod changed.
- In co-op, loading a medium-sized world can stop at "ShardManager PostLoad" and never finish. Versions 0.7.4 to 0.8.3 have the same problem. A fix is being tested.

## 0.8.3

Runtime 0.8.3 is for game build 26719430. Lua API 1.5.0 and native ABI 1 are unchanged. Existing mods keep working without a change.

### Fixed

- At rare starts, the game used its own file although a mod had changed it with `mt2.data`, and the log did not say so. Changed texts now reach the game from memory, so no other program can lock them. Files from `mt2.data.overlay` stay open while the game runs, for the same reason.
- The Framework now checks at startup that the game gets every changed file. If one is missing, it tries again for up to one second, then writes an error with the file, the mod and the cause.
- In co-op, players no longer match when one of them runs without a changed file.
- A copy in `cache/data` that cannot be written no longer stops all data changes. Unchanged copies are not written again.

These changes protect against locks by other programs. The game could still use its own shaders at some starts, see 0.8.4.

### Known issues

- In co-op, loading a medium-sized world can stop at "ShardManager PostLoad" and never finish. Versions 0.7.4 to 0.8.2 have the same problem. A fix is being tested.

## 0.8.2

Runtime 0.8.2 is for game build 26719430. Lua API 1.5.0 and native ABI 1 are unchanged. Existing mods keep working without a change.

### Fixed

- Native plugins with an answer buffer under 4 MiB now load. Before, the Framework ran none of their requests. If an answer does not fit, `request` returns the size it needs, and the same call with a larger buffer returns the answer without running the operation again.
- When a native plugin does not load, the log always names a cause. Before, it could end at "Native plugin initialization rejected".

Automated tests cover both changes.

### Known issues

- In co-op, loading a medium-sized world can stop at "ShardManager PostLoad" and never finish. Versions 0.7.4 to 0.8.1 have the same problem. A fix is being tested.

## 0.8.1

Runtime 0.8.1 is for game build 26719430. Lua API 1.5.0 and native ABI 1 are unchanged. Existing mods keep working and get the new look without a change.

### Changed

- Windows, overlays and messages of mods now use the font and the colours of the game. The Framework reads the font from your game files. If that fails, it uses a Windows font and writes the reason to the log.
- Messages from `mt2.ui.notify` fade in at the bottom of the screen, above the tool bars. They no longer cover windows at the top.
- New mod windows open below the status panel of the game, not on top of it.

### Known issues

- In co-op, loading a medium-sized world can stop at "ShardManager PostLoad" and never finish. Versions 0.7.4 and 0.8.0 have the same problem. A fix is being tested.

## 0.8.0

Runtime 0.8.0 is for game build 26719430. It adds Lua API 1.5.0. Native ABI 1 is unchanged. Existing mods keep working.

### Added

- Lua mods can add their own rows to windows of the game with `mt2.ui.add_rows`: text, buttons and checkboxes. The first places are the quest tab of a character (`npc.quests`) and the general tab of a zone (`zone.general`). `mt2.ui.rows` changes the rows and tells which button was clicked and for which object. The window grows with its rows.
- `mt2.ui.alert` adds a notice to the alert list of the game, with your own title.
- New example `window-rows`: notes for quest givers, opened from the quest tab.
- Native C++ mods can hook two more functions: the visibility decision of every character (`character.visibility.3a2170`) and the submission of a display list to the graphics card (`render.submit.9c8c10`). Only one mod can own each hook.
- For the Multiplayer mod: a running co-op session can continue without a player who left, without loading the world again. This works once a Multiplayer version uses it.

### Changed

- `shared_sha256` from `mt2.data.changes` now also covers scenery added with `mt2.content.register`. The name and the material of an object do not count.
- Because of that, a scenery mod keeps you from joining players who do not have it, starting with the next Multiplayer version. This also applies to mods with `"multiplayer": "singleplayer"`, because their objects stay in the catalog of the game. Install the mod on every PC, or disable it and restart the game.

### Known issues

- In co-op, loading a medium-sized world can stop at "ShardManager PostLoad" and never finish. Version 0.7.4 has the same problem. A fix is being tested.

## 0.7.4

Runtime 0.7.4 is for game build 26719430. Lua API 1.4.0 and native ABI 1 are unchanged. Existing mods keep working. Update before you save a world without one of its mods.

### Fixed

- Saving a world no longer deletes the world data of mods that are not running. Until now, the data a mod had stored in the world was missing from every save made while the mod was disabled, removed, stopped by an error or not allowed in co-op. The data now stays in the save and is back when the mod runs again. The log names the mods whose data was kept. Data that an older version already dropped is only in saves made before that.

## 0.7.3

Runtime 0.7.3 is for game build 26719430. Lua API 1.4.0 and native ABI 1 are unchanged. Existing mods keep working.

### Fixed

- Fast mouse clicks are no longer lost. When the press and the release of a button fell into the same frame, the game ignored the click. This happened mostly in co-op. The release now reaches the game one frame later.

## 0.7.2

Runtime 0.7.2 is for game build 26719430. Lua API 1.4.0 and native ABI 1 are unchanged. Existing mods keep working.

### Added

- Native C++ mods can now hook three quest functions of a visitor: taking a quest from a giver (`quest.visitor.collect.3f1020`), choosing the next goal (`quest.visitor.goals.3f11b0`), and the cleanup of quests after a level-up (`quest.visitor.level_cleanup.3efc50`). A mod can use them for quest chains, for example. Only one mod can own each hook.

## 0.7.1

Runtime 0.7.1 is for game build 26719430. Lua API 1.4.0 and native ABI 1 are unchanged. Existing mods keep working.

### Added

- Native C++ mods can now hook the update of every character in the game, `character.update.3a4e50`. A mod can use it to change how characters move, for example for mounts. Only one mod can own this hook, and it must remove the hook before a co-op session starts.

## 0.7.0

Runtime 0.7.0 is for game build 26719430. It adds Lua API 1.4.0 with 43 new functions. Native ABI 1 is unchanged.

### Added

- Lua mods can change the game's own data files with `mt2.data`: prices, capacities, limits, texts, icons and models. Each mod changes only the values it names, so several mods can edit the same file. The Framework reports when two mods set the same value differently. The files in the game folder stay untouched. Such mods need the new `data` capability and a game restart after a change.
- `mt2.timer` runs functions later or repeatedly. `mt2.task` lets a script wait for time, an event or a confirmed action without stopping the game. Lua coroutines are available too.
- Mods can offer functions to each other with `mt2.mods.export` and `mt2.mods.call`, and send their own events with `mt2.events.emit`.
- The developer tools have a Lua console. Type Lua code, or a command that a mod added with `mt2.commands.add`. `/help` lists all commands.
- Shortcuts take key names and modifiers such as `"Ctrl+Shift+F8"`. `mt2.input.down` tells whether a key is held.
- New UI parts: overlays, short notices, text input, choice lists, color picker, tables, progress bars, headings, separators and tooltips. Windows can set their first size.
- Settings can offer a list of options and a description. The new event `config_changed` tells a mod that a setting changed, `day_started` that a new in-game day began.
- `mt2.files` reads files from the mod folder, `mt2.json` converts JSON, and `mt2.storage` can list and remove stored values.
- `mt2fw new` has the template `tweak` for a mod that changes game values.
- Five new examples: `data`, `tasks`, `mods`, `files` and `widgets`.

### Changed

- Lua errors show the call stack and short file names such as `main.lua:12`.
- A shortcut fires only with exactly its modifiers held. `F8` no longer fires while Ctrl, Shift or Alt is down.
- The Lua console replaces the JSON console in the developer tools.
- In co-op, the comparison of shared mods includes changed game data. Pictures, materials, windows and translations do not count.

### Fixed

- `mt2.actions.status` finds an action while `action_completed` runs, also when several actions run in the same frame.
- `mt2.events.off` now frees the callback. Until now its memory stayed in use until the mod was reloaded.

## 0.6.7

Runtime 0.6.7 is for game build 26719430. Multiplayer 0.1.0-beta.38 needs this Runtime. Multiplayer 0.1.0-beta.37 runs with Runtime 0.6.5 or later.

Lua API 1.3.0, native ABI 1 and step draft 10 are unchanged. Existing mods keep working.

### Added

- The Multiplayer plugin can now hook the three game functions that connect two buildings with a flight, teleporter or vehicle route. It needs them to build the same route on every player's game.

## 0.6.6

Runtime 0.6.6 is for game build 26719430. Multiplayer 0.1.0-beta.37 needs Runtime 0.6.5 or later and runs faster with this one.

Lua API 1.3.0, native ABI 1 and step draft 10 are unchanged. Existing mods keep working.

### Changed

- Co-op sessions run faster. In every game tick the Framework checks the shared game steps and now reads the game memory for that check in one pass instead of field by field. On the test PC its share of a Host tick dropped from about 15 ms to 3.5 ms; together with Multiplayer 0.1.0-beta.37 a two-player session ran about 3 times as many ticks per second (13 to 39).

## 0.6.5

Runtime 0.6.5 is for game build 26719430. Multiplayer 0.1.0-beta.36 needs this Runtime.

Lua API 1.3.0 and native ABI 1 are unchanged. Existing mods keep working.

### Added

- When the players' worlds in a co-op session drift apart, the Multiplayer plugin can now reload every player's world from the Host's save and continue the session instead of ending it. The Framework saves the Host's world into memory, outside the save folders, and loads the same bytes on every player's game.
- For native plugin authors: step draft 10 adds `resync_capture`, `resync_collect`, `resync_read`, `resync_stage` and `resync_release` and the `MT2FW_MT2_StepSpec.resync` record. A plugin built for step draft 9 is refused by this Runtime. See the experimental steps docs.

### Changed

- At start, the Framework removes leftover resync files from the owned profile and logs how many it removed.
- For native plugin authors who build against the Framework source: the passive Subscriber motion readers are in `adapters/mt2/sdk/`. They are not part of the modder package.

### Fixed

- Loading a large world in co-op, such as Worlds of Titans, no longer closes both games. Toons that plan new tasks while the world loads now run in the same order on every player's game.
- A co-op session now starts with a save in which a Subscriber is logged in inside a dungeon. Until now the start failed on every player's game.
- A native mod that refuses to start now shows its own reason in the Mods list, for example which Framework version it needs. Until now the list showed only "Native plugin initialization rejected".
- In local Multiplayer test profiles, a large world no longer ends the session while its diagnostic start record is written.

## 0.6.4

Runtime 0.6.4 is for game build 26719430. Multiplayer 0.1.0-beta.34 needs this Runtime.

Lua API 1.3.0 and native ABI 1 are unchanged. Existing mods keep working.

### Added

- For native plugin authors: the export `MT2FW_MT2_TickPhase` returns the phase of the game frame the calling thread is in, from any thread and without a lock. `MT2FW_MT2_TICK_PHASE_SHARED` names the phases that run the same on every co-op player. The Framework routes world random numbers by the same rule, so a plugin can route its own shared state, such as object IDs, the same way. See the experimental trace docs.

### Fixed

- After a co-op session error you can leave the game again. Quit and the window close no longer hang: a clean error returns to the title screen, any other error closes the game.
- Starting a co-op world no longer drifts out of sync when the screen of one player picks random numbers while the world loads.
- In a running co-op world, menus, effects and other things on screen no longer take random numbers from the shared world, so they can no longer push the players' worlds apart.
- The Framework log no longer causes short stutters. It keeps its file open instead of opening it again for every line.

### Changed

- For bug reports, the Framework records in which part of the game frame each world random number is picked and writes a summary to the `diagnostics` folder of the profile. It writes at most two log lines per frame.

## 0.6.3

Runtime 0.6.3 is for game build 26719430. Multiplayer 0.1.0-beta.33 needs this Runtime.

Lua API 1.3.0 and native ABI 1 are unchanged. Existing mods keep working.

### Fixed

- A Multiplayer co-op session that starts a new world no longer fails with "Ordered peer covered world witness differs from local Host witness". The spin of the title transition no longer draws from the game's world random source, so a slow frame on one player no longer changes the generated world.

### Changed

- The player docs are rewritten for players first: install, update and troubleshooting come before the modder pages.

## 0.6.2

Lua API 1.3.0 and native ABI 1 are unchanged. Existing mods keep working.

### Fixed

- The Multiplayer step routes run on game build 26719430. The Multiplayer plugin can use this Framework release.
- The experimental gameplay operation `development.set_active` no longer calls the wrong game function on build 26719430.

### Changed

- The NPC respawn query no longer gets its own presentation random source. Build 26719430 no longer makes this call.

## 0.6.1

Lua API 1.3.0 and native ABI 1 are unchanged. Existing mods keep working.

### Fixed

- The Framework runs on the MMORPG Tycoon 2 update of 17 November 2026 (Steam build 26719430). Older game builds are no longer supported.
- An unknown game version no longer turns the whole Framework off. The Framework logs a warning and starts; each game feature checks its own game code and stays off when it does not match.

### Known issues

- The Multiplayer step routes are not ported to build 26719430 yet. The Multiplayer plugin needs a later Framework release.

## 0.6.0

Lua API 1.3.0 and native ABI 1 are unchanged. Existing mods keep working.

### Changed

- The Framework log is now `mt2fw.log` in your Framework profile folder, and its per-topic logs are in `mt2fw_logs`. Older versions wrote `mt2mp.log` and `mt2mp_logs`; you can delete those.
- The Vortex extension moved to its own repository, [MMORPGTycoon2-Vortex](https://github.com/DooDesch-Mods/MMORPGTycoon2-Vortex). Install it from Nexus as before.
- The SDK examples no longer carry their own copies of the SDK files. They use the `sdk` folder of the SDK package. `mt2fw new` still creates a complete mod project.
- The mod template tells you to set `api_version` to the oldest Lua API that has every function you call.

### Removed

- Multiplayer code and names left the Framework. The Multiplayer mod is a separate Framework plugin.
- The Framework no longer checks for the old standalone Multiplayer (`MT2_Multiplayer.dll`).

## 0.5.8

### Fixed

- Prevent the Windows cursor from appearing over the game cursor when Card Vault is loaded.

## 0.5.7

### Added

- Support the next Multiplayer beta's ability editor.

### Fixed

- Reduce delays between Multiplayer world updates when background tasks finish.

## 0.5.6

### Added

- Support viewing character cards and renaming classes together in Multiplayer Early Beta 29.

## 0.5.5

### Added

- Support Multiplayer Early Beta 27's NPC synchronization fix when players use different camera views.

## 0.5.4

### Fixed

- Prevent multiplayer sessions from stopping during an autosave.
- Fix a multiplayer hang when the game cancels character tasks.
- Close the Client's autosave notice and restore editing after its shared autosave finishes.

### Added

- Let native mods check the loaded Framework version before starting.

## 0.5.3

### Added

- Add the native GameMaster window hook required for hiring and firing GameMasters in the next Multiplayer beta.

## 0.5.2

### Added

- Add the native character-update hooks required by the next Multiplayer beta. They let Multiplayer keep movement, turning and attribute recovery consistent when players use different camera views.

### Fixed

- Allow native code verification to recognize multiple owned hooks inside one function.

## 0.5.1

### Fixed

- Keep building selection from changing the shared simulation's random state in Multiplayer.

## 0.5.0

### Added

- Add native support for Multiplayer startup, world updates, shared saves and session exit.
- Include the experimental native recovery interface and matching Step and Recovery SDK headers, guides and machine contracts. Existing Lua mods keep all 254 API functions.

### Fixed

- Keep the shared simulation paused when completing Road, Wall or Pass tools.
- Allow a fresh Leave after a failed save without replaying the failed save or clearing its error.
- Retain the native hold at a connection interruption boundary.
- Keep simulation clocks aligned after a Multiplayer world reload.

## 0.4.0

### Added

- Build terrain inspectors and world tools with Region lookup and individual or batched height-grid samples.
- Look up a specific network node, pipe, project or building service from Lua.
- Change purchase and subscription fees together from Lua and check when the change is complete.
- Start with the new Terrain Reader example and query recipes. Editor hints and API documentation cover all 254 Lua functions.

### Fixed

- Close the game without a crash when Lua mods are installed.
- Keep matching Framework and Lua API versions when regenerating the SDK.
- Avoid unnecessary native rebuilds when generated API files have not changed.

## 0.3.2

### Changed

- Reduce startup pauses for compatible mods by setting up several game features together.

## 0.3.1

### Added

- Send Multiplayer chat messages with Enter when using Early Beta 22 or later.
- Modders can connect Enter in a native text field to a button in the same window with `submit`.

### Changed

- Keep the text field focused after sending. Holding Enter sends once, and clicking away never sends a message.

## 0.3.0

### Added

- Build character editors, Dungeon tools and management mods with Lua.
- Place and edit modular buildings, scenery, paths, walls and terrain through the game's native tools.
- Create NPCs, Monsters and Bosses; edit quests, Boss phases and Monster Zones.
- Manage staff, research projects, server networks, fees, loans, marketing and game releases.
- Use typed editor completion, generated function pages and a machine contract for the new gameplay APIs.
- Browse the available gameplay operations with the complete Gameplay API Explorer example.

### Changed

- See the result of your world edits, with clear failure causes when the game cannot confirm a change.
- Reloading or disabling a Lua mod cancels its old pending world edits. Old references cannot affect a newly loaded world.

### Compatibility

- These gameplay APIs are experimental. Their world-changing operations currently run in singleplayer; a `shared` manifest does not synchronize them in Multiplayer.

## 0.2.6

### Added

- Support the shared right-click block tool used by Multiplayer Early Beta 18.

### Changed

- Extend native input diagnostics to handle the right mouse button.


## 0.2.5

### Updated

- Add the matching native support for Multiplayer Early Beta 17, including shared scenery, groups and building history.
- Keep existing Lua mods and native plugins compatible.

### Fixed

- Deliver diagnostic mouse presses and releases in separate game updates so native game buttons can receive a complete click.
- Keep diagnostic clicks tied to the intended game window and cursor entry state.

### Install

Close the game and update the Framework Runtime. Players only need the Runtime ZIP; the separate SDK on GitHub is for creating mods.

## 0.2.4

### Added

- Open Lua mod apps from Mods, with an optional game-desktop icon and no extra function key.
- Create native Lua windows with text fields, buttons, tabs, panels and PNG images.
- Build searchable lists and flexible layouts with the document renderer.
- Read building types and transforms, region ownership, finances, rating and fun from Lua.
- Three complete Lua examples, with updated editor types and API documentation.

### Fixed

- Reloading a Lua app with a desktop icon no longer triggers a duplicate-icon game assertion.

### Compatibility

- New functions require Lua API 1.1.0. Existing API 1.0 mods remain supported. Native ABI 1 is unchanged; UI operations remain experimental.

## 0.2.3

### Added

- Identify modded sessions in the game's own log, helping VectorStorm and mod authors investigate bug and crash reports.
- List each mod's ID, version and type before it runs, followed by its activation status.

## 0.2.2

### Changed

- Updated for the next Multiplayer Early Beta.

### Fixed

- Prevent some multiplayer edits from being blocked when several mod features are active.

## 0.2.1

### Added

- Add the named Monster placement route used by the next Multiplayer Early Beta. The Framework keeps hook ownership and exact game-version checks in one place.

### Compatibility

- Lua API 1.0.0 and native ABI 1 remain unchanged. Existing Lua mods and native plugin interfaces keep their contracts.

## 0.2.0

### Added

- Experimental patches for Lua and C++ plugins. Run Before/After callbacks around game updates and object creation through named targets.
- One shared callback order across Lua and native plugins, with priorities, explicit ordering rules and readable conflict diagnostics.
- A typed time policy for Framework requests, with one writer per target and visible rejection reasons.
- Complete Lua observer, time-policy and native C++ examples, with editor types and an agent-readable patch contract.

### Changed

- Lua reload validates the replacement patch set before switching. A rejected replacement keeps the previous mod and callback order active.
- Empty Update targets skip patch payload construction when no mod subscribes.

### Compatibility

- Lua API 1.0.0 and native ABI 1 remain unchanged. The patch extension is experimental and requires Framework 0.2.0.
- Time policies require a proven standalone session. They affect Framework requests; native game clock controls keep their behavior.

## 0.1.6

### Added

- Native mod apps can add their own icon to the game desktop, with a separate launch request for each app.
- Native mod apps can open the original New Game wizard and observe its state. An already open wizard keeps the player's name, map seed and current page.
- Experimental app integration guide and machine contract for native mod authors.

### Compatibility

- Multiplayer uses the new app operations and requires this Runtime or newer. Lua API 1.0.0 and native C ABI 1 remain unchanged.

## 0.1.5

### Added

- Support for the optional MT2 Profiler mod, with bounded native captures and exported reports.
- Versioned experimental native services for instrumented sections, shared event routes and owned hooks.

### Fixed

- Native mod windows can be opened again after closing them with the game's X button.
- The game's first world snapshot receives explicit pre-ready metadata, separate from normal save confirmations.

## 0.1.4

### Added

- Open Mods... from the in-game menu, just above Options....
- Launch mod apps from their entry in Mods. Each mod can have its own Open button without needing a separate function key.
- Native blue game windows, text fields, buttons and image previews for mod authors. MT2 Card Vault is the first mod to use them.

## 0.1.3

### Added

- Open Mods from its new icon on the game desktop, or press F10. The native window puts installed mods, settings and Lua reload in one place.
- See reload errors with their file and line directly in Mods. A failed replacement keeps the previous instance running.

### Changed

- A cleaner Mods window with a dark theme, clear selection and mod details. Mod windows stay out of the way while you manage your mods.

### Fixed

- Machine-contract and schema links now work when reading the documentation on GitHub, on the website and offline.

## 0.1.2

### Fixed

- The Mods menu now appears when you press F10. Thanks to Escara for reporting the issue.
- Opening Mods for the first time captures mouse and text input correctly. Closing it returns control to the game.

### Changed

- The menu and portable helper now start in English. German is still available through the language button.

## 0.1.1

- Separate the player runtime from the developer SDK. Nexus distributes only the runtime; the complete SDK remains a separate GitHub download.
- Replace the bundled Python CLI in the runtime with a small native package validator. Existing Vortex deployment keeps the same check command.
- Keep the portable helper, full CLI, GLB importer, examples and offline documentation in the SDK. The helper installs its bundled runtime without deploying developer files.
- Validate the runtime file inventory before packaging and before Nexus upload. Lua API 1.0.0 and native ABI 1 are unchanged.


## 0.1.0 development preview

- Standalone core, loader and MT2 adapter source with vendored native dependencies.
- Separate Lua states, mod-owned subscriptions and transactional script replacement.
- Native C ABI 1, native world actions and static GLB scenery conversion.
- Portable German/English helper, CLI, Lua and C++ templates.
- Original icon and documentation theme, illustrated guides and offline documentation.
- One versioned Lua API contract generates editor definitions, reference and agent-readable data.

Published as [v0.1.0](https://github.com/DooDesch-Mods/MMORPGTycoon2-ModFramework/releases/tag/v0.1.0), with framework 0.1.0 and separate Vortex extension 0.1.1. The tag identifies the exact accepted package source. Multiplayer bridge acceptance and human newcomer timing remain pending.
