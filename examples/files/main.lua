-- SPDX-License-Identifier: MIT
-- names.json is part of this mod, so players can edit it without touching the script.
local names = mt2.files.json("names.json")
mt2.log.info("Loaded " .. #names.heroes .. " hero names")

for _, file in ipairs(mt2.files.list()) do mt2.log.debug("Mod file: " .. file) end

local text = mt2.json.encode({first = names.heroes[1]}, true)
mt2.log.info("As JSON: " .. text .. " and back: " .. mt2.json.decode(text).first)
