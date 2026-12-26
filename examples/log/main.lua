-- SPDX-License-Identifier: MIT
mt2.log.debug("Debug detail")
mt2.log.info("Mod prepared")
mt2.log.warn("Example warning")
mt2.log.error("Example error log; logging alone does not disable a mod")
mt2.commands.add("problem", "Notes a test problem; the next start asks about it", function()
    return mt2.report.problem("This is a test from the log example")
end)
