---
title: Read the world
---

# Read the world

Reading never changes the game and also works in co-op. Most functions need the capability `world.read`, and `objects.*` needs `objects.read`. Read after `world_ready`, for example in a timer or a shortcut.

## What you can read

| Data | Function |
| --- | --- |
| Cash, subscribers online, clock, today's income and expenses | [`world.simulation`](../reference/functions/world-simulation.md) |
| Rating and fun of the MMO | [`world.software`](../reference/functions/world-software.md) |
| The selected object, and type and variant of a building | [`objects.selected`](../reference/functions/objects-selected.md), [`objects.building`](../reference/functions/objects-building.md) |
| NPCs, monsters and bosses | [`actors.list`](../reference/functions/actors-list.md) |
| Quests of an NPC | [`quests.list`](../reference/functions/quests-list.md) |
| Monster zones | [`monsters.zones`](../reference/functions/monsters-zones.md) |
| Monster types and classes with stats, looks and abilities | [`characters.list`](../reference/functions/characters-list.md) |
| Prices, loans, staff, rules and campaigns | [`management`](../reference/index.md#mt2-management) |
| Mood and needs of a subscriber | [`subscribers.get`](../reference/functions/subscribers-get.md) |
| Regions and ground height | [`regions.get`](../reference/functions/regions-get.md), [`terrain.heights`](../reference/functions/terrain-heights.md) |
| Dungeons | [`dungeons`](../reference/index.md#mt2-dungeons) |
| Servers and cables | [`network.snapshot`](../reference/functions/network-snapshot.md) |
| Projects and developers | [`projects.catalogue`](../reference/functions/projects-catalogue.md), [`development.staff`](../reference/functions/development-staff.md) |

## From a list to one thing

List functions return tables with a `handle`. Pass the handle on to get details:

```lua
for _, npc in ipairs(mt2.npcs.list()) do
    if npc.npc_type == 0 then
        local quests = mt2.quests.list(npc.handle)
        mt2.log.info(npc.name .. " has " .. #quests .. " quests")
    end
end
```

`npc_type` is 0 for quest givers, 1 for guards and 2 for class trainers.

## The region at a position

```lua
local camera = mt2.camera.get()
local region = mt2.regions.at(camera.focus_x, camera.focus_z)
if region then
    local details = mt2.regions.get(region)
    mt2.log.info(details.name .. ", level " .. details.level .. " to " .. details.max_level)
end
```

`regions.at` returns `nil` outside the map. The example also needs the capability `camera`.

## Services of a building

```lua
local selected = mt2.objects.selected()
if selected then
    for _, service in ipairs(mt2.management.services(selected.handle)) do
        mt2.log.info(service.config_key .. " costs " .. service.price)
    end
end
```

## Long lists

`regions.list`, `terrain.heights` and `terrain.contours` return their results in pages. Pass `next_offset` to the next call until `complete` is true:

```lua
local offset = 0
repeat
    local page = mt2.regions.list(offset)
    for _, handle in ipairs(page.handles) do
        mt2.log.info(mt2.regions.get(handle).name)
    end
    offset = page.next_offset
until page.complete
```

## Keep it fast

Large lists take time. Read them when the player opens your window or once a second, and keep the result in a variable. The [Profiler](../guides/profiling.md) shows how long your mod takes.
