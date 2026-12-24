-- SPDX-License-Identifier: MIT
-- F9 brings the dead monsters of every zone back.
mt2.input.bind("respawn", "F9", function()
    if not mt2.world.status().loaded then return end
    mt2.task.run(function()
        local count = 0
        for _, zone in ipairs(mt2.monsters.zones()) do
            if not mt2.world.status().loaded then return end
            local action = mt2.task.wait_action(mt2.monsters.respawn_zone(zone.handle))
            if action.status == "confirmed" then
                count = count + action.result.respawned
            else
                mt2.log.warn(zone.name .. ": " .. action.cause)
            end
        end
        mt2.ui.notify(count .. " monsters are back")
    end)
end)
