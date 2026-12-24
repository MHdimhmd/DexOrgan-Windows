#include <catch2/catch_test_macros.hpp>
#include "dexorgan/categories.hpp"
using namespace dexorgan;
TEST_CASE("default categories") { auto r = CategoryRules::defaults(); REQUIRE(r.categories().size() == 8); }
TEST_CASE("classification") {
    auto r = CategoryRules::defaults(); Exclusion w;
    CHECK(r.classify("a.JPG", false)->subcategory == "Photos");
    CHECK(r.classify("x.pdf", false)->subcategory == "PDF");
    CHECK(r.classify("Homework3.docx", false)->subcategory == "Assignments");
    CHECK(r.classify("b.docx", false)->subcategory == "Word");
    CHECK(r.classify("c.7z", false)->category == "Archives");
    for (auto n : {"s.exe", "s.msi", "s.dll", "s.sys", "s.bat", "s.cmd", "s.ps1", "s.com", "s.scr"}) { CHECK(!r.classify(n, true, &w)); CHECK(w == Exclusion::Executable); }
    CHECK(!r.classify("q.lnk", false, &w)); CHECK(w == Exclusion::ShortcutNotEnabled);
    CHECK(r.classify("q.url", true)->subcategory == "Shortcuts");
    CHECK(!r.classify("z.weird", true, &w)); CHECK(w == Exclusion::Unknown);
    CHECK(!r.classify("noext", true));
}
