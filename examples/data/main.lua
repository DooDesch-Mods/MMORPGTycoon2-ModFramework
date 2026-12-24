-- SPDX-License-Identifier: MIT
-- Changes values in the game's own data files. The game reads them once at startup.
local factor = mt2.config.define("network_factor", {type="integer", default=2, min=1, max=10,
    label="Network range and capacity", description="Applies after a game restart."})

mt2.data.set("buildings/definitions/Inn.def", "mmoBuildingDefinition/maxResidents", 9999)

-- [name=Wan] picks one of many blocks. A function gets the old value of every match.
local wan = "mmoNetworkNodeDefinition[name=Wan]"
for _, value in ipairs({"capacity", "reach"}) do
    mt2.data.set("network_node_definitions.def", wan .. "/" .. value, function(old) return old * factor end)
end

mt2.events.on("world_ready", function()
    for _, file in ipairs(mt2.data.changes().files) do
        mt2.log.info(file.path .. " changed by " .. table.concat(file.mods, ", "))
    end
end)
