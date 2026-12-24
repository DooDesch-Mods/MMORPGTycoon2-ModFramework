-- SPDX-License-Identifier: MIT
-- A task reads like a list of steps. Waiting pauses only the task, never the game.
mt2.task.run(function()
    local world = mt2.task.wait_event("world_ready")
    mt2.ui.notify("Welcome to " .. world.name)
    mt2.task.wait(30)
    mt2.ui.notify("Your world has been running for 30 seconds")
end)

local opened = mt2.time.clock()
local reminder = mt2.timer.every(15 * 60, function()
    local minutes = math.floor((mt2.time.clock() - opened) / 60)
    mt2.ui.notify("You have been playing for " .. minutes .. " minutes")
end)

mt2.events.on("day_started", function(event) mt2.log.info("Day " .. event.day .. " begins") end)
mt2.events.on("world_leave", function() mt2.timer.cancel(reminder) end)
