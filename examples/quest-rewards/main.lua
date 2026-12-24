-- SPDX-License-Identifier: MIT
-- Raises the gold of every quest to a minimum, one quest after the other.
local running = false
local total, done, failed = 0, 0, 0

mt2.config.define("gold", {type = "integer", default = 100, label = "Minimum gold", min = 1, max = 100000})

local function find_quests(gold)
    local found = {}
    for _, npc in ipairs(mt2.npcs.list()) do
        if npc.npc_type == 0 then -- 0 is a quest giver
            for _, quest in ipairs(mt2.quests.list(npc.handle)) do
                if quest.gold_reward < gold then found[#found + 1] = quest end
            end
        end
    end
    return found
end

local function raise_all()
    mt2.task.wait() -- the world cannot be read while a window is drawn
    local gold = mt2.config.get("gold")
    local quests = find_quests(gold)
    total, done, failed = #quests, 0, 0
    for _, quest in ipairs(quests) do
        if not mt2.world.status().loaded then break end
        local action = mt2.task.wait_action(mt2.quests.set_rewards(quest.handle, false, quest.xp_reward, gold))
        if action.status == "confirmed" then
            done = done + 1
        else
            failed = failed + 1
            mt2.log.warn(quest.name .. ": " .. action.cause)
        end
    end
    running = false
end

mt2.ui.window("Quest rewards", function()
    if not mt2.world.status().loaded then
        mt2.ui.text("Load a world.")
        return
    end
    if mt2.ui.button("Raise all quests") and not running then
        running = true
        mt2.task.run(raise_all)
    end
    if total > 0 then mt2.ui.progress((done + failed) / total, done .. " of " .. total) end
    if failed > 0 then mt2.ui.text("Failed: " .. failed .. ". The log names them.") end
end)
