#pragma once
#include <stddef.h>
#include "native_steps_draft.h"
#include "native_step_recovery_draft.h"
#include "native_step_membership_draft.h"
#ifdef __cplusplus
#define MT2FW_ABI_ASSERT static_assert
#else
#define MT2FW_ABI_ASSERT _Static_assert
#endif
MT2FW_ABI_ASSERT(MT2FW_MT2_STEP_DRAFT_VERSION == 10u, "Step draft must match the consumer");
MT2FW_ABI_ASSERT(MT2FW_ABI_VERSION == 1u, "Stable native plugin ABI differs");
MT2FW_ABI_ASSERT(MT2FW_MT2_PATCHES_VERSION == 1u, "Patch protocol must remain compatible");
MT2FW_ABI_ASSERT(sizeof(void*) == 8, "Windows x64 is required");
MT2FW_ABI_ASSERT(sizeof(MT2FW_MT2_StepServiceDraftV1) == 112, "Step service draft 10 size differs");
MT2FW_ABI_ASSERT(offsetof(MT2FW_MT2_StepServiceDraftV1, exit_save) == 64, "Step exit-save slot differs");
MT2FW_ABI_ASSERT(offsetof(MT2FW_MT2_StepServiceDraftV1, resync_capture) == 72, "Step resync capture slot differs");
MT2FW_ABI_ASSERT(offsetof(MT2FW_MT2_StepServiceDraftV1, resync_release) == 104, "Step resync release slot differs");
MT2FW_ABI_ASSERT(sizeof(MT2FW_MT2_StepSpec) == 160, "Step specification layout differs");
MT2FW_ABI_ASSERT(offsetof(MT2FW_MT2_StepSpec, resync) == 152, "Step resync record slot differs");
MT2FW_ABI_ASSERT(sizeof(MT2FW_MT2_ResyncRecord) == 200, "Resync record layout differs");
MT2FW_ABI_ASSERT(offsetof(MT2FW_MT2_ResyncRecord, save_sha256) == 96, "Resync record digest offset differs");
MT2FW_ABI_ASSERT(offsetof(MT2FW_MT2_ResyncRecord, nonce) == 160, "Resync record nonce offset differs");
MT2FW_ABI_ASSERT(sizeof(MT2FW_MT2_ResyncStage) == 48, "Resync stage layout differs");
MT2FW_ABI_ASSERT(sizeof(MT2FW_MT2_SnapshotRequest) == 128, "Snapshot request layout differs");
MT2FW_ABI_ASSERT(offsetof(MT2FW_MT2_SnapshotRequest, nonce) == 56, "Snapshot nonce offset differs");
MT2FW_ABI_ASSERT(offsetof(MT2FW_MT2_SnapshotRequest, witness_sha256) == 96, "Snapshot witness offset differs");
MT2FW_ABI_ASSERT(MT2FW_MT2_SNAPSHOT_ARM == 1 && MT2FW_MT2_SNAPSHOT_CLIENT_CACHE == 6 && MT2FW_MT2_SNAPSHOT_ARM_PERIODIC == 7,
                 "Snapshot operation values differ");
MT2FW_ABI_ASSERT(sizeof(MT2FW_MT2_QueryStepServiceDraftFn) == sizeof(void*), "Step query function pointer differs");
MT2FW_ABI_ASSERT(sizeof(MT2FW_MT2_RecoveryReceipt) == 720, "Recovery receipt layout differs");
MT2FW_ABI_ASSERT(sizeof(MT2FW_MT2_RecoverySpec) == 136, "Recovery spec layout differs");
MT2FW_ABI_ASSERT(sizeof(MT2FW_MT2_RecoveryRequest) == 216, "Recovery request layout differs");
MT2FW_ABI_ASSERT(sizeof(MT2FW_MT2_RecoveryPublication) == 88, "Recovery publication layout differs");
MT2FW_ABI_ASSERT(sizeof(MT2FW_MT2_StepRecoveryDraftV1) == 40, "Recovery query table layout differs");
MT2FW_ABI_ASSERT(sizeof(MT2FW_MT2_RetainMembersRequest) == 112, "Member request layout differs");
MT2FW_ABI_ASSERT(offsetof(MT2FW_MT2_RetainMembersRequest, survivors) == 48, "Member request cohort offset differs");
MT2FW_ABI_ASSERT(sizeof(MT2FW_MT2_StepMembershipDraftV1) == 24, "Membership query table layout differs");
