-- SPDX-License-Identifier: MIT
-- F9 switches between normal and fast game speed.
mt2.config.define("fast", {type = "number", default = 3, label = "Fast speed", min = 1, max = 10})

mt2.input.bind("toggle_speed", "F9", function()
    if not mt2.world.status().loaded then return end
    local clock = mt2.time.get()
    local speed = clock.speed > 1 and 1 or mt2.config.get("fast")
    mt2.time.set(false, speed)
    mt2.log.info("Game speed: " .. speed)
end)
