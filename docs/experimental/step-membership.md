---
title: Continue a session after a member left
---

# Continue a session after a member left

The optional native **Step membership draft 1** makes the frozen member list of a
running session smaller. The remaining players continue in the loaded world.
Query `MT2FW_MT2_QueryStepMembershipDraft` with version **1**. When the export is
absent, the remaining players have to load the world again.

Read the [machine contract](../public/api/experimental/step-membership.json) and
`adapters/mt2/sdk/native_step_membership_draft.h`. Only the active native
Multiplayer mod with a bound Step lease and [Recovery observer](step-recovery.md)
can use it.

## Order of a change

1. The Host picks the last tick with the old list and tells everyone.
2. Every remaining process runs to that tick and compares its world digest.
3. Each one switches `proof` and `local_proof` to the new list and calls
   `retain_members` from its held service.
4. The Host continues when all remaining processes returned `OK`.

A list with only the Host is allowed. Session, generation, snapshot UUID, seed and
tick count stay the same. The new list applies from the next tick.

## Results

| Result | Meaning |
| --- | --- |
| `OK` | The list is smaller. `observe` has to report exactly the remaining processes. |
| `BUSY` | Nothing changed. An ordered snapshot or a native Save is not finished. Try again at a later held service. |
| `INVALID` | Nothing changed, the Step stays held. The receipt names the cause. |
| `FAILED` | The Step lease is failed. |

After `BUSY` and `INVALID`, switch both proofs back before the service returns.

## Lost connection

`observe` may hold back a departure while the remaining processes run to the last
distributed tick. Report the old cohort until then, call `retain_members` and
report the remaining processes from the next boundary on. Without a change within
a few seconds, report the departure: the watch becomes `INTERRUPTED`, no further
tick runs, and the [recovery](step-recovery.md) with a new load follows.

An ordered snapshot needs the acknowledgement of every member. When a member
leaves before its acknowledgement, the snapshot cannot finish and the call keeps
returning `BUSY`.
