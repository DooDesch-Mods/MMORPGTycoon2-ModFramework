-- SPDX-License-Identifier: MIT
-- Notes on the map: a tool in the Scenery tab places them, the game's demolition tool removes them.
local notes = {}
local next_id = 1

mt2.tools.add({
    id = "notes",
    name = {english = "Map notes", german = "Kartennotizen"},
    description = {english = "Marks a place on the map.", german = "Markiert einen Ort auf der Karte."},
    icon = "icon-landmark",
    tab = "Scenery",
    radius = 12,
    choices = {
        {id = "idea", name = {english = "Idea", german = "Idee"}, icon = "icon-inspect"},
        {id = "problem", name = {english = "Problem", german = "Problem"}, icon = "icon-warn"}
    }
})

local function changed()
    mt2.tools.things("notes", notes)
    mt2.storage.set("notes", notes, "world")
end

mt2.tools.on("notes", function(event)
    if event.action == "click" then
        notes[#notes + 1] = {id = tostring(next_id), kind = event.choice, x = event.x, z = event.z, radius = 12}
        next_id = next_id + 1
        changed()
    elseif event.action == "remove" then
        for index, note in ipairs(notes) do
            if note.id == event.thing then table.remove(notes, index) break end
        end
        changed()
    end
end)

mt2.events.on("world_ready", function()
    notes = mt2.storage.get("notes", {}, "world")
    next_id = 1
    for _, note in ipairs(notes) do next_id = math.max(next_id, tonumber(note.id) + 1) end
    mt2.tools.things("notes", notes)
end)
mt2.events.on("world_leave", function() mt2.tools.things("notes", {}) end)

mt2.ui.overlay("top_right", function()
    local tool = mt2.tools.state("notes")
    if tool.selected then mt2.ui.text(#notes .. " notes, next: " .. tool.choice) end
end)
