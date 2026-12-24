-- SPDX-License-Identifier: MIT
local difficulty = mt2.config.define("difficulty", {type="string", default="normal",
    options={"easy", "normal", "hard"}, label="Difficulty"})
local name, color, overlay = "My guild", {0.9, 0.6, 0.2}, true

mt2.ui.window("Widgets", function()
    mt2.ui.heading("Guild")
    name = mt2.ui.input("Name", name)
    color = mt2.ui.color("Banner", color)
    local picked = mt2.ui.choice("Difficulty", difficulty, {"easy", "normal", "hard"})
    if picked ~= difficulty then mt2.config.set("difficulty", picked) end
    mt2.ui.tooltip("Also available in the Mods window")
    mt2.ui.separator()
    if mt2.ui.button("Announce") then mt2.ui.notify(name .. " is recruiting") end
    mt2.ui.same_line()
    if mt2.ui.button("Alert") and mt2.world.status().loaded then
        mt2.ui.alert(name, "The guild has room for 6 more members.", "success")
    end
    mt2.ui.same_line()
    overlay = mt2.ui.checkbox("Overlay", overlay)
    mt2.ui.progress(0.4, "4 of 10 members")
    mt2.ui.table({"Member", "Level"}, {{"Ada", 12}, {"Grace", 9}})
end, {width=420, height=360})

mt2.ui.overlay("top_right", function()
    if overlay then mt2.ui.text(name .. " | " .. difficulty) end
end)

-- Runs for changes from this window and from the Mods window.
mt2.events.on("config_changed", function(event)
    if event.key == "difficulty" then difficulty = event.value end
end)

mt2.input.bind("overlay", "Ctrl+Shift+O", function() overlay = not overlay end)
mt2.events.on("update", function()
    if mt2.input.down("F7") then overlay = true end
end)
