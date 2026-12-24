---
title: Change game values
---

# Change game values

The game keeps prices, limits, texts, icons and models in data files. A mod can change them with a few lines of Lua and the capability `data`. This is the easiest way to change how the game plays.

This is a complete mod. An inn takes 5000 residents instead of 1000:

```lua
mt2.data.set("buildings/definitions/Inn.def", "mmoBuildingDefinition/maxResidents", 5000)
```

1. Create a mod from the template:

   ```powershell
   mt2fw new yourname.tweak C:/MT2Mods/default/mods/yourname.tweak --template tweak
   ```

2. Change `main.lua`.
3. Restart the game. The game reads its files once at startup, so **Reload Lua** does not work for these mods.

The files in the game folder stay as they are. When the player removes your mod, the old values are back after a restart.

## Where is what?

| Files | Contents |
| --- | --- |
| `businessconfig.vrt` | Salaries, upkeep, the price of a region, loan interest |
| `gamevalues.vrt` | Speed of developers and Game Masters, bugs, inn capacity in percent |
| `releasepointsconfig.vrt` | Release points per area |
| `buildings/definitions/*.def` | Cost, capacity, services and ratings of each building |
| `network_node_definitions.def`, `network_pipe_definitions.def` | Capacity, reach, cost and upkeep of servers and cables |
| `techs/base.vrt` | Technologies: hours, cost, requirements and bonuses |
| `gizmo/definition/*.def` | Doors, keys, chests and gold in dungeons |
| `tweak/tweak.vrt` | Size limits of modular buildings |
| `default/classes`, `default/monsters`, `default/npcs`, `default/dungeonbosses` | Default characters with attributes and abilities |
| `goals/*.vrt` | Goals and their conditions |
| `i18n/<language>/00-base.vrt` | All texts of the game |
| `*.win` | The game's own windows |
| `*.png` | Icons and pictures |

To see everything, open `Data/MMORPG.zip` in the game folder with any ZIP program and look inside. Do not change that file. From Lua, `mt2.data.list("buildings/definitions")` lists a folder and `mt2.data.read(path)` returns a file.

## Name a value

A data file consists of blocks with values:

```text
mmoNetworkNodeDefinition
{
    name "Wan";
    capacity 20;
    reach 500.0;
}
```

A *selector* is the way to a value, with `/` between the steps:

| Selector | Finds |
| --- | --- |
| `mmoBusinessConfig/devSalary` | the value `devSalary` in the block `mmoBusinessConfig` |
| `mmoNetworkNodeDefinition[name=Wan]/capacity` | the value in the block whose `name` is `Wan` |
| `mmoNetworkNodeDefinition[2]/capacity` | the value in the second block of this name |
| `mmoNetworkNodeDefinition/cost` | the cost of every node |
| `mmoReleasePointsConfig/*/map` | the value `map` in any block one level down |
| `**/cost` | every `cost` in the file, at any depth |

A selector that finds nothing raises an error with the file and the selector. So a typo or a renamed value after a game update does not stay unnoticed.

## Calculate with the old value

Pass a function instead of a value. It runs for every match and returns the new value. This makes all buildings half as expensive:

```lua
for _, name in ipairs(mt2.data.list("buildings/definitions")) do
    local file = "buildings/definitions/" .. name
    if #mt2.data.get(file, "mmoBuildingDefinition/cost") > 0 then
        mt2.data.set(file, "mmoBuildingDefinition/cost", function(old) return old // 2 end)
    end
end
```

## Let the player decide

`mt2.config.define` returns the current setting. The player changes it in the Mods window and restarts the game. This is the complete `data` example:

<<< ../../examples/data/main.lua{lua}

## Replace icons, models and other files

Put your files into a folder of your mod, with the same paths as in the game, and lay the folder over the game files:

```text
yourname.icons/
  mod.json
  main.lua
  overlay/
    icon-inn.png
```

```lua
mt2.data.overlay("overlay")
```

New files are added, files with the same path replace the original. For text files, prefer `mt2.data.set`: it changes one value and leaves the rest to other mods and to game updates.

## More

- [`data.insert`](../reference/functions/data-insert.md) adds blocks or texts, and [`data.remove`](../reference/functions/data-remove.md) deletes them.
- [`data.write`](../reference/functions/data-write.md) replaces a whole text file.
- [`data.changes`](../reference/functions/data-changes.md) tells which mods changed which files.

## Several mods, one file

Mods load one after the other, and each one sees the changes of those before it. If two mods set the same value differently, the later one wins and the log names both.

## In co-op

| Your mod changes | `multiplayer` in `mod.json` |
| --- | --- |
| Prices, limits or anything else that affects the game | `shared`. Every player needs the same mod, version and settings. |
| Only pictures, materials, windows or texts | `local`. Only you see it. |

`mt2.data.changes().shared_sha256` is one value for everything that affects the
game: changed game values and scenery from `mt2.content.register`. It is the same
for two players when their games match. The name and the material of a scenery
object do not count.

## Try it safely

Changed values affect every world you open with the mod. Test with a copy of your save.
