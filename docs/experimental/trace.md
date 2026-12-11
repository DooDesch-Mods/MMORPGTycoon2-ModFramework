---
title: Trace shared counters per tick
---

# Trace shared counters per tick

The native **Trace draft 1** shows where the game thread is inside one original
`coreGame::Go` and which code changed a shared counter there. It is a
diagnostic for lockstep multiplayer. It is separate from Step draft 9 and does
not change the stable native ABI or the Lua API. Query
`MT2FW_MT2_QueryTraceDraft` with exact draft version **1** and sizes. Read the
[machine contract](../public/api/experimental/trace.json) and
`adapters/mt2/sdk/native_trace_draft.h`.

## Phases

Every frame of the game thread runs through these phases:

| Phase | Covers |
| --- | --- |
| `SYSTEMS` | Go entry until GameUpdate: the first system pass, Timer included |
| `SIMULATION` | the original GameUpdate |
| `TASK_DRAIN` | the Framework task drain after GameUpdate |
| `FRAMEWORK` | Framework work around GameUpdate: Lua frame, desktop, patches |
| `UI` | Mode update, screen update and the late system pass |
| `DRAW` | the Game draw |
| `PRESENT` | the rest of Go after the draw |
| `COMMAND` | the held step boundary where peers apply commands |
| `WORKER` | any other thread |

A registered counter that changes during `UI`, `DRAW` or `PRESENT` is a local
error: peers run these phases at their own pace, so the change makes them
diverge. The Framework logs each such change once per counter, phase and
caller in the `trace` log with the caller's image RVA.

## Counters

The Framework registers the Default RNG as `game.default_rng` and records every
Default draw with its helper, caller, phase, system and the RNG state before the
draw. A native plugin registers its own shared counters, such as ID counters,
with `register_counter` on the game thread. The Framework samples every counter
at each phase boundary and counts its changes per phase. A plugin that hooks
the code changing a counter calls `observe` with the value before the change
and the native caller, so the log names that caller. Counters belong to the
plugin that registered them and stop being sampled when it retires.

## Dump and compare

`dump` writes the retained ring to
`diagnostics/tick-trace-<process>-<n>.json` in the Framework folder. Use reason
`DIVERGENCE` when peers disagree and `REQUEST` otherwise. The ring holds the
last 65536 entries.

Compare the dumps of two peers:

```powershell
python tools/trace_diff.py left.json right.json
```

The tool aligns ticks by step tick, or by frame when a dump has no step ticks,
and names the first draw that differs in phase, callee, helper, caller or state.
It compares main-thread entries; `--workers` adds worker entries. Exit code 0
means no difference, 1 a difference, 2 unreadable input.
