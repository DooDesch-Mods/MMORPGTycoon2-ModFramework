#pragma once
#include "native_step_recovery_draft.h"
#ifdef __cplusplus
extern "C" {
#endif
#define MT2FW_MT2_STEP_MEMBERSHIP_DRAFT_VERSION 1u
/* Continue the same session without the members that left. Every remaining
   process calls this for itself at the same completed tick; Framework compares
   neither ticks nor world digests between processes. The new list applies from
   tick+1. Session, generation, snapshot UUID, seed and tick count stay. */
typedef struct MT2FW_MT2_RetainMembersRequest {
    uint32_t size,reserved;
    uint64_t lease,session,world_epoch;
    uint64_t tick;                       /* last completed tick */
    uint8_t old_mask,new_mask;
    uint8_t reserved1[6];
    /* Original identities of the slots in new_mask; zero for all others. */
    MT2FW_MT2_RecoveryCohort survivors;
} MT2FW_MT2_RetainMembersRequest;
typedef struct MT2FW_MT2_StepMembershipDraftV1 {
    uint32_t size,version;
    void* context;
    /* Call from the held Step service. Requires a bound Recovery observer that
       still reports the old cohort; from the next boundary on it reports exactly
       the survivors. The consumer may hold back a departure until all remaining
       processes completed tick. new_mask is a proper subset of old_mask with the Host and the
       local slot; the Host alone is allowed.
       Switch proof and local_proof to new_mask right before the call.
       OK       the list is smaller; Recovery watches the remaining members.
       BUSY     nothing changed, still HELD: an ordered snapshot or a native Save
                is not finished. Try again at a later held service.
       INVALID  nothing changed, still HELD: the request was rejected.
       FAILED   the Step lease is FAILED.
       After BUSY and INVALID switch both proofs back before the service returns.
       The receipt carries the cause. */
    MT2FW_MT2_Result (MT2FW_CALL *retain_members)(void*,const MT2FW_MT2_RetainMembersRequest*,MT2FW_MT2_StepReceipt*);
} MT2FW_MT2_StepMembershipDraftV1;
/* Absent in older Framework versions; a consumer then reloads the world. */
typedef MT2FW_MT2_Result (MT2FW_CALL *MT2FW_MT2_QueryStepMembershipDraftFn)(const MT2FW_Host*,uint32_t,MT2FW_MT2_StepMembershipDraftV1*,uint32_t);
#ifdef __cplusplus
}
#endif
