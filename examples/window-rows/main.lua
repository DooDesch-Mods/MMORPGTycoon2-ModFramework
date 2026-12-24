-- SPDX-License-Identifier: MIT
-- A status line and a button in the quest tab of a quest giver. The button opens the window of this mod.
local notes = {}
local open_for, window
local status = ""

mt2.ui.add_rows("npc.quests", {
    {id="state", type="text"},
    {id="open", type="button", text="Notes..."}
})

local function close()
    if window then mt2.events.off(window) end
    window = nil
end

-- mt2.ui.window adds a window with every call, so the mod keeps the one it has open.
local function open(uid)
    open_for = uid
    window = window or mt2.ui.window("Quest giver notes", function()
        local text = mt2.ui.input("Note", notes[open_for] or "")
        if text ~= (notes[open_for] or "") then
            notes[open_for] = text ~= "" and text or nil
            mt2.storage.set("notes", notes, "world")
        end
        if mt2.ui.button("Close") then close() end
    end)
end

mt2.events.on("world_ready", function()
    notes = mt2.storage.get("notes", {}, "world")
    close()
end)

mt2.events.on("render", function()
    local rows = mt2.ui.rows("npc.quests", {state={text=status}})
    if not rows.visible then return end
    local note = notes[rows.uid]
    status = note and "Note: " .. note or "No note for this quest giver"
    for _, id in ipairs(rows.clicked) do
        if id == "open" then open(rows.uid) end
    end
end)
