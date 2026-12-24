#include "dexorgan/organizer.hpp"
#include "dexorgan/mover.hpp"
#include "dexorgan/platform.hpp"
#include <algorithm>
namespace dexorgan {
ApplyReport applyPlan(const Plan& plan, History& h) {
    ApplyReport r;
    if (!plan.approved) { r.messages.push_back("refused: plan is not approved"); return r; }
    r.opId = h.beginOperation(plan.id);
    for (const auto& e : plan.entries) {
        std::error_code ec;
        // Safety re-validation: destination must stay inside the plan root, source must be unchanged.
        auto rel = e.destDir.lexically_relative(plan.root);
        bool inside = !rel.empty() && rel.native()[0] != '.';
        if (!inside || !fs::is_regular_file(fs::symlink_status(e.source, ec)) || platform::isLinkOrReparse(e.source) ||
            platform::isHiddenOrSystem(e.source) || fs::file_size(e.source, ec) != e.size || fileMtime(e.source) != e.mtime) {
            r.skippedChanged++; r.messages.push_back("skipped (changed/missing since preview): " + e.source.u8string());
            continue;
        }
        long long id = h.addPending(r.opId, e.source, e.destDir / e.source.filename());
        auto m = moveFileUnique(e.source, e.destDir);
        if (m.ok) { h.markDone(id, m.finalPath); r.moved++; }
        else { h.setStatus(id, "failed"); r.failed++; r.messages.push_back("failed: " + e.source.u8string() + ": " + m.error); }
    }
    h.finishOperation(r.opId, r.failed ? "partial" : "completed");
    return r;
}
UndoReport undoOperation(History& h, long long opId) {
    UndoReport r;
    if (opId == 0) opId = h.latestUndoableOperation();
    r.opId = opId;
    if (!opId) { r.messages.push_back("nothing to undo"); return r; }
    auto mv = h.moves(opId);
    std::reverse(mv.begin(), mv.end());
    for (auto& m : mv) {
        if (m.status != "done") continue;
        fs::path dst = fs::u8path(m.dest), src = fs::u8path(m.source);
        std::error_code ec;
        if (!fs::is_regular_file(fs::symlink_status(dst, ec))) { r.missing++; r.messages.push_back("missing, cannot restore: " + m.dest); continue; }
        auto res = moveFileUnique(dst, src.parent_path(), src.filename().u8string());
        if (!res.ok) { r.messages.push_back("restore failed: " + m.dest + ": " + res.error); continue; }
        h.setStatus(m.id, "reverted");
        r.restored++;
        if (res.finalPath != src) { r.renamed++; r.messages.push_back("original path occupied, restored as: " + res.finalPath.u8string()); }
    }
    h.finishOperation(opId, "reverted");
    return r;
}
RecoveryReport recoverPending(History& h) {
    RecoveryReport r;
    for (auto& m : h.pending()) {
        std::error_code ec;
        fs::path src = fs::u8path(m.source), dst = fs::u8path(m.dest);
        bool s = fs::exists(src, ec), d = fs::exists(dst, ec);
        if (!s && d) { h.markDone(m.id, dst); r.markedDone++; }   // move completed before crash
        else { h.setStatus(m.id, "failed"); r.markedFailed++; }  // source still in place (or both gone): nothing to undo
        // Note: if a unique-renamed destination was used the intended dest may not match; source is then reported failed.
    }
    return r;
}
}
