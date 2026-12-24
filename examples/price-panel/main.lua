-- SPDX-License-Identifier: MIT
-- Shows both prices of the MMO and changes them with buttons.
local fees
local message = ""

mt2.events.on("world_ready", function() fees = mt2.management.fees() end)
mt2.events.on("world_leave", function() fees = nil end)

local function change(purchase, subscription)
    mt2.task.run(function()
        mt2.task.wait() -- the world cannot be changed while a window is drawn
        local action = mt2.task.wait_action(mt2.management.set_fees(purchase, subscription))
        message = action.status == "confirmed" and "Saved." or action.cause
        if mt2.world.status().loaded then fees = mt2.management.fees() end
    end)
end

mt2.ui.window("Prices", function()
    if not fees then
        mt2.ui.text("Load a world.")
        return
    end
    mt2.ui.text("Purchase: " .. fees.purchase)
    mt2.ui.text("Per month: " .. fees.subscription)
    if mt2.ui.button("Purchase +1") then change(fees.purchase + 1, fees.subscription) end
    if mt2.ui.button("Per month +1") then change(fees.purchase, fees.subscription + 1) end
    mt2.ui.text(message)
end)
