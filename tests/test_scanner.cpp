#include <catch2/catch_test_macros.hpp>
#include "common.hpp"
#include "dexorgan/planner.hpp"
using namespace dexorgan;
TEST_CASE("scanner skips protected items and plan roundtrip") {
    TempDir t; touch(t.p / "a.png"); touch(t.p / "desktop.ini"); touch(t.p / "Thumbs.db"); touch(t.p / ".hidden.txt");
    touch(t.p / "setup.exe"); touch(t.p / "x.lnk"); touch(t.p / "u.zzz"); fs::create_directory(t.p / "MyFolder");
    ScanOptions o; auto items = scanDesktop(t.p, CategoryRules::defaults(), o);
    REQUIRE(items.size() == 8);
    auto p = buildPlan(t.p, items, o);
    REQUIRE(p.entries.size() == 1); CHECK(p.entries[0].destDir == t.p / "Folders" / "Media" / "Photos");
    CHECK(!p.approved);
    p.save(t.p / "plan.txt"); Plan q; REQUIRE(Plan::load(t.p / "plan.txt", q));
    CHECK(q.entries.size() == 1); CHECK(q.id == p.id); CHECK(!q.approved);
    CHECK(fs::exists(t.p / "a.png")); // scanning/planning never moves
}
