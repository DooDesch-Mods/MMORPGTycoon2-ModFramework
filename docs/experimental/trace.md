---
title: Trace shared counters per tick
---

# Trace shared counters per tick

The native **Trace draft 1** shows where the game thread is inside one original
`coreGame::Go` and which code changed a shared counter there. It is a
diagnostic for lockstep multiplayer. It is separate from Step draft 10 and does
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

A registered counter that changes during `UI`, `DRAW` or `PRESENT` while a
world is loaded and running, solo or in multiplayer, is a local error: peers
run these phases at their own pace, so the change makes them diverge. The
Framework logs each such change at error level once per counter, phase and
caller in the `trace` log with the caller's image RVA, and counts it in
`local_errors`. On the title screen, in menus and during world creation the
same change is logged at info level and not counted. During a world load the
load rule of the step driver moves main-thread Default draws to local streams.
A change made only by worker-thread calls in that window is logged at info
level and not counted, because workers run at their own timing. A call that is
still running at a phase boundary names its caller in the window where its
write lands.

## Random routing

In a running world, solo or in multiplayer, and throughout a multiplayer
session, a Default RNG draw stays on the shared generator only when it happens
on the game thread in `SIMULATION` or `TASK_DRAIN`, or on the worker that runs
the one admitted ToonPlan. Every other draw uses a local generator, one stream
per helper and caller, reseeded when a session starts. During a world load the
load rule decides: main-thread draws use local streams and the loading threads
keep the shared generator. From the first task drain of the load until the
load ends, worker draws follow the rule above, so only the worker of the
admitted ToonPlan stays shared. A game Pathfinder task draws from its own
stream per run, seeded from its request. A short list of exact call sites stays
local also inside the shared phases (preview puppets, scenery patterns,
character jumps, building widgets and the shader calls). In a multiplayer
session three exact calls that no trace run has shown in a running world also
stay local: the two camera direction draws and the title transition spin. When a running world ends, the
trace writes every routing decision per call site, phase and thread to
`diagnostics/rng-routes-<process>-<n>.json` and logs the totals per phase.

## Tick phase query

Framework 0.6.4 exports `MT2FW_MT2_TickPhase`, a function of type
`MT2FW_MT2_TickPhaseFn` that needs no trace query and no plugin owner.
Resolve it once with `GetProcAddress` on the Framework module. It runs on any
thread without a lock or a stack walk, so a plugin can call it on every object
allocation. It returns the phase of the calling thread as an
`MT2FW_MT2_TracePhase`: the game thread's current phase, `WORKER` on every
other thread, and `OUTSIDE` outside `coreGame::Go` or while the tick trace is
not installed.

The Default RNG routing reads the same value. `MT2FW_MT2_TICK_PHASE_SHARED`
is true for `SIMULATION` and `TASK_DRAIN`, the phases that run in the same order
on every peer. A plugin that routes its own shared state, such as an ID
counter, by this macro follows the same rule as the Framework's random routing.
`UI` covers Mode update, screen update and the late system pass as one phase,
so tool updates and previews report `UI`.

## Counters

The Framework registers the Default RNG as `game.default_rng` and records every
Default draw, including the vector and color helpers, and every Default seed (from a number, the clock or a string) with
its function, caller, phase, system and the RNG state before it. A native plugin registers its own shared counters, such as ID counters,
with `register_counter` on the game thread. The Framework samples every counter
at each phase boundary and counts its changes per phase. A plugin that hooks
the code changing a counter calls `observe` with the value before the change
and the native caller, so the log names that caller. Counters belong to the
plugin that registered them and stop being sampled when it retires.

## Dump and compare

`dump` writes the retained ring to
`diagnostics/tick-trace-<process>-<n>.json` in the Framework folder. Use reason
`DIVERGENCE` when peers disagree and `REQUEST` otherwise. The ring holds the
last 65536 entries. The dump also carries the game-thread time the trace spent
per frame (`cost`, and `world_cost` for the current running world), split
into stack walks, log writes and the world check; the log reports the
running-world cost when the world ends. The trace writes at most two log lines
per frame and reuses the stack walk of a call site, so its own peak stays
small.

Compare the dumps of two peers:

```powershell
python tools/trace_diff.py left.json right.json
```

The tool aligns ticks by step tick, or by frame when a dump has no step ticks,
and names the first draw that differs in phase, callee, helper, caller or state.
It compares main-thread entries; `--workers` adds worker entries. Exit code 0
means no difference, 1 a difference, 2 unreadable input.
