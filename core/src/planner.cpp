#include "dexorgan/planner.hpp"
#include <chrono>
#include <fstream>
#include <map>
#include <random>
#include <sstream>
namespace dexorgan {
static std::string newId() {
    auto now = std::chrono::system_clock::now().time_since_epoch().count();
    std::mt19937_64 rng((unsigned long long)now);
    std::ostringstream o; o << std::hex << (unsigned long long)now << "-" << (rng() & 0xffffff);
    return o.str();
}
Plan buildPlan(const fs::path& desktop, const std::vector<ScanItem>& items, const ScanOptions& opt) {
    Plan p; p.id = newId(); p.desktop = desktop; p.root = desktop / fs::u8path(opt.rootFolderName);
    for (const auto& it : items) {
        if (it.status != ItemStatus::Movable) { p.skipped.push_back(it); continue; }
        PlanEntry e; e.source = it.path; e.category = it.cls.category; e.subcategory = it.cls.subcategory;
        e.destDir = p.root / fs::u8path(e.category);
        if (!e.subcategory.empty()) e.destDir /= fs::u8path(e.subcategory);
        e.size = it.size; e.mtime = it.mtime;
        p.entries.push_back(std::move(e));
    }
    return p;
}
std::string describePlan(const Plan& p) {
    std::ostringstream o;
    std::map<std::string, int> counts;
    for (auto& e : p.entries) counts[e.category + "/" + e.subcategory]++;
    o << "Plan " << p.id << (p.approved ? " [approved]" : " [preview only]") << "\nDestination root: " << p.root.u8string() << "\n";
    for (auto& [k, n] : counts) o << "  " << k << ": " << n << " file(s)\n";
    for (auto& e : p.entries) o << "  move  " << e.source.filename().u8string() << " -> " << e.destDir.u8string() << "\n";
    for (auto& s : p.skipped) o << "  keep  " << s.path.filename().u8string() << " (" << toString(s.status) << ")\n";
    o << p.entries.size() << " to move, " << p.skipped.size() << " left untouched\n";
    return o.str();
}
// Format: header lines then tab-separated entries. Paths are UTF-8.
bool Plan::save(const fs::path& file) const {
    std::ofstream f(file, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f << "DEXORGAN-PLAN 1\nid\t" << id << "\ndesktop\t" << desktop.u8string() << "\nroot\t" << root.u8string()
      << "\napproved\t" << (approved ? 1 : 0) << "\n";
    for (auto& e : entries)
        f << "E\t" << e.source.u8string() << "\t" << e.destDir.u8string() << "\t" << e.category << "\t" << e.subcategory
          << "\t" << e.size << "\t" << e.mtime << "\n";
    return (bool)f;
}
bool Plan::load(const fs::path& file, Plan& p) {
    std::ifstream f(file, std::ios::binary);
    std::string line;
    if (!f || !std::getline(f, line) || line != "DEXORGAN-PLAN 1") return false;
    p = Plan{};
    while (std::getline(f, line)) {
        std::vector<std::string> c; std::string cell; std::istringstream ss(line);
        while (std::getline(ss, cell, '\t')) c.push_back(cell);
        if (c.size() < 2) continue;
        if (c[0] == "id") p.id = c[1];
        else if (c[0] == "desktop") p.desktop = fs::u8path(c[1]);
        else if (c[0] == "root") p.root = fs::u8path(c[1]);
        else if (c[0] == "approved") p.approved = c[1] == "1";
        else if (c[0] == "E" && c.size() >= 7) {
            PlanEntry e; e.source = fs::u8path(c[1]); e.destDir = fs::u8path(c[2]); e.category = c[3]; e.subcategory = c[4];
            e.size = std::stoull(c[5]); e.mtime = std::stoll(c[6]); p.entries.push_back(e);
        } else return false;
    }
    return !p.id.empty();
}
}
