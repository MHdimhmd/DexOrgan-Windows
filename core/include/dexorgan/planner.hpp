#pragma once
#include "dexorgan/scanner.hpp"
namespace dexorgan {
struct PlanEntry { fs::path source; fs::path destDir; std::string category, subcategory; std::uintmax_t size = 0; long long mtime = 0; };
struct Plan {
    std::string id; fs::path desktop; fs::path root;
    std::vector<PlanEntry> entries; std::vector<ScanItem> skipped;
    bool approved = false;
    bool save(const fs::path& file) const;
    static bool load(const fs::path& file, Plan& out);
};
Plan buildPlan(const fs::path& desktop, const std::vector<ScanItem>& items, const ScanOptions& opt);
std::string describePlan(const Plan& p);
}
