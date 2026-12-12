#pragma once
/* Tick trace draft. Query its exact version before using any sized struct. */
#include "native_services.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MT2FW_MT2_TRACE_DRAFT_VERSION 1u
#define MT2FW_MT2_TRACE_NAME_BYTES 48u
#define MT2FW_MT2_TRACE_PATH_BYTES 520u

/* Phase of the game thread inside one original coreGame::Go. A registered
   counter that changes during UI, DRAW or PRESENT while a world is loaded and
   running is logged and counted as a local error; elsewhere it is noted. */
typedef enum MT2FW_MT2_TracePhase {
    MT2FW_MT2_TRACE_OUTSIDE=0,
    MT2FW_MT2_TRACE_SYSTEMS=1,
    MT2FW_MT2_TRACE_SIMULATION=2,
    MT2FW_MT2_TRACE_TASK_DRAIN=3,
    MT2FW_MT2_TRACE_FRAMEWORK=4,
    MT2FW_MT2_TRACE_UI=5,
    MT2FW_MT2_TRACE_DRAW=6,
    MT2FW_MT2_TRACE_PRESENT=7,
    MT2FW_MT2_TRACE_COMMAND=8,
    MT2FW_MT2_TRACE_WORKER=9
} MT2FW_MT2_TracePhase;

typedef enum MT2FW_MT2_TraceDumpReason {
    MT2FW_MT2_TRACE_DUMP_REQUEST=1,
    MT2FW_MT2_TRACE_DUMP_DIVERGENCE=2
} MT2FW_MT2_TraceDumpReason;

/* A shared counter in game memory, 1-64 bytes. The name is 1-47 characters
   of a-z, 0-9, '.', '_' or '-' and unique among active counters. */
typedef struct MT2FW_MT2_TraceCounter {
    uint32_t size,width;
    uint64_t address;
    char name[MT2FW_MT2_TRACE_NAME_BYTES];
} MT2FW_MT2_TraceCounter;

typedef struct MT2FW_MT2_TraceState {
    uint32_t size,phase;
    uint64_t frame,step;
    uint64_t retained,overwritten;
    uint64_t local_errors;
} MT2FW_MT2_TraceState;

/* path is UTF-8. cause is set when the dump fails. */
typedef struct MT2FW_MT2_TraceDump {
    uint32_t size,reason;
    uint64_t frame,retained,overwritten;
    char path[MT2FW_MT2_TRACE_PATH_BYTES];
    char cause[256];
} MT2FW_MT2_TraceDump;

typedef struct MT2FW_MT2_TraceDraftV1 {
    uint32_t size,version;
    void* context;
    /* Game thread. Writes the counter id; the counter stays until the owner retires. */
    MT2FW_MT2_Result (MT2FW_CALL *register_counter)(void*,const MT2FW_MT2_TraceCounter*,uint32_t* id);
    /* Any thread. Records one access of an owned counter: its value before the
       change and the native caller address that changed it. */
    MT2FW_MT2_Result (MT2FW_CALL *observe)(void*,uint32_t id,uint64_t value_before,uint64_t caller);
    /* Any thread. Writes the retained ring to the Framework diagnostics folder. */
    MT2FW_MT2_Result (MT2FW_CALL *dump)(void*,uint32_t reason,MT2FW_MT2_TraceDump*);
    /* Any thread. Copies the current phase, frame and ring counts. */
    MT2FW_MT2_Result (MT2FW_CALL *read)(void*,MT2FW_MT2_TraceState*);
} MT2FW_MT2_TraceDraftV1;

typedef MT2FW_MT2_Result (MT2FW_CALL *MT2FW_MT2_QueryTraceDraftFn)(const MT2FW_Host*,uint32_t,MT2FW_MT2_TraceDraftV1*,uint32_t);

/* Exported as MT2FW_MT2_TickPhase since Framework 0.6.4; resolve it once with
   GetProcAddress. Any thread, no lock and no stack walk. Returns the
   MT2FW_MT2_TracePhase of the calling thread: the game thread's current phase,
   WORKER on every other thread, OUTSIDE outside coreGame::Go and while the tick
   trace is not installed. The Framework routes Default RNG draws by the same
   value: a phase for which MT2FW_MT2_TICK_PHASE_SHARED is true runs in the same
   order on every peer, every other phase is local. */
typedef uint32_t (MT2FW_CALL *MT2FW_MT2_TickPhaseFn)(void);
#define MT2FW_MT2_TICK_PHASE_SHARED(phase) ((phase)==MT2FW_MT2_TRACE_SIMULATION||(phase)==MT2FW_MT2_TRACE_TASK_DRAIN)

#ifdef __cplusplus
}
#endif
