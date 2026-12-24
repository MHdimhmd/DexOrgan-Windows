#include <catch2/catch_test_macros.hpp>
#include "common.hpp"
#include "dexorgan/mover.hpp"
using namespace dexorgan;
TEST_CASE("numbered names") { CHECK(numberedName("a.txt", 2) == fs::path("a (2).txt")); }
TEST_CASE("never overwrites") {
    TempDir t; fs::create_directories(t.p / "d"); touch(t.p / "d" / "f.txt", "old"); touch(t.p / "d" / "f (1).txt", "old1"); touch(t.p / "f.txt", "new");
    auto r = moveFileUnique(t.p / "f.txt", t.p / "d");
    REQUIRE(r.ok); CHECK(r.finalPath.filename() == "f (2).txt");
    CHECK(slurp(t.p / "d" / "f.txt") == "old"); CHECK(slurp(r.finalPath) == "new"); CHECK(!fs::exists(t.p / "f.txt"));
}
TEST_CASE("refuses dir occupied by file") { TempDir t; touch(t.p / "d"); std::string e; CHECK(!ensureDirectory(t.p / "d", e)); }
