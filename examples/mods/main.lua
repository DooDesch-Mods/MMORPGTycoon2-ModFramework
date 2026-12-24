-- SPDX-License-Identifier: MIT
local greetings = 0

-- Other mods call this with mt2.mods.call("example.mods", "greet", "Ada").
mt2.mods.export("greet", function(name)
    greetings = greetings + 1
    mt2.events.emit("example.mods:greeted", {name = name, count = greetings})
    return "Hello, " .. name
end)

mt2.events.on("example.mods:greeted", function(event)
    mt2.log.info(event.name .. " was greeted, total " .. event.count)
end)

-- Type /greet Ada into the Lua console of the developer tools.
mt2.commands.add("greet", "Greets a person: /greet NAME", function(name)
    return mt2.mods.call("example.mods", "greet", name or "you")
end)

mt2.events.on("world_ready", function()
    -- Use another mod only when the player has it.
    local other = mt2.mods.get("example.data")
    if other and other.active then mt2.log.info("Found " .. other.name .. " " .. other.version) end
    mt2.log.info(mt2.mods.call("example.mods", "greet", "world"))
end)
