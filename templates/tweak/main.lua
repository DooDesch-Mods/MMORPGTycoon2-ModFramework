-- SPDX-License-Identifier: MIT
-- Changes game values at startup. Restart the game after every change.
-- Find files with mt2.data.list("buildings/definitions") and read them with mt2.data.read(path).
local residents = mt2.config.define("residents", {type="integer", default=5000, min=100, max=20000,
    label="Residents per inn", description="Applies after a game restart."})

mt2.data.set("buildings/definitions/Inn.def", "mmoBuildingDefinition/maxResidents", residents)
