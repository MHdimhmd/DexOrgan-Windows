#include <catch2/catch_test_macros.hpp>
#include "common.hpp"
#include "dexorgan/organizer.hpp"
using namespace dexorgan;
TEST_CASE("apply requires approval, journals, undo restores") {
    TempDir t; auto desk = t.p / "Desktop"; fs::create_directories(desk / "Folders" / "Media" / "Photos");
    touch(desk / "Folders" / "Media" / "Photos" / "keep.txt", "k"); touch(desk / "a.png", "A"); touch(desk / "r.pdf", "R"); touch(desk / "run.bat");
    History h(t.p / "h.db"); ScanOptions o;
    auto p = buildPlan(desk, scanDesktop(desk, CategoryRules::defaults(), o), o);
    auto r0 = applyPlan(p, h); CHECK(r0.moved == 0); CHECK(fs::exists(desk / "a.png"));
    p.approved = true; auto r = applyPlan(p, h);
    REQUIRE(r.moved == 2); CHECK(fs::exists(desk / "Folders/Media/Photos/a.png")); CHECK(fs::exists(desk / "Folders/Media/Photos/keep.txt"));
    CHECK(fs::exists(desk / "run.bat"));
    for (auto& m : h.moves(r.opId)) CHECK(m.status == "done");
    touch(desk / "a.png", "occupier");
    auto u = undoOperation(h); CHECK(u.restored == 2); CHECK(u.renamed == 1);
    CHECK(slurp(desk / "a (1).png") == "A"); CHECK(slurp(desk / "a.png") == "occupier"); CHECK(fs::exists(desk / "r.pdf"));
    for (auto& m : h.moves(r.opId)) CHECK(m.status == "reverted");
    CHECK(undoOperation(h).opId == 0);
}
TEST_CASE("changed source since preview is skipped") {
    TempDir t; touch(t.p / "a.png", "A"); History h(t.p / "h.db"); ScanOptions o;
    auto p = buildPlan(t.p, scanDesktop(t.p, CategoryRules::defaults(), o), o); p.approved = true;
    touch(t.p / "a.png", "AAAA"); auto r = applyPlan(p, h); CHECK(r.moved == 0); CHECK(r.skippedChanged == 1);
}
TEST_CASE("recovery of pending entries") {
    TempDir t; touch(t.p / "s1.txt"); fs::create_directories(t.p / "d"); touch(t.p / "d" / "s2.txt");
    History h(t.p / "h.db"); auto op = h.beginOperation("x");
    h.addPending(op, t.p / "s1.txt", t.p / "d" / "s1.txt"); h.addPending(op, t.p / "s2.txt", t.p / "d" / "s2.txt");
    auto rr = recoverPending(h); CHECK(rr.markedFailed == 1); CHECK(rr.markedDone == 1); CHECK(h.pending().empty());
}
