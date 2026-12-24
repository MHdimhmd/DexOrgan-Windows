#pragma once
#include "dexorgan/history.hpp"
#include "dexorgan/planner.hpp"
namespace dexorgan {
struct ApplyReport { long long opId = 0; int moved = 0, failed = 0, skippedChanged = 0; std::vector<std::string> messages; };
struct UndoReport { long long opId = 0; int restored = 0, renamed = 0, missing = 0; std::vector<std::string> messages; };
struct RecoveryReport { int markedDone = 0, markedFailed = 0; };
// Refuses unless plan.approved. Re-validates every source (exists, regular, unchanged size/mtime) before moving.
ApplyReport applyPlan(const Plan& plan, History& h);
UndoReport undoOperation(History& h, long long opId = 0);
// Resolve entries left 'pending' by a crash.
RecoveryReport recoverPending(History& h);
}
