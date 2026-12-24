#pragma once
#include "dexorgan/categories.hpp"
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
namespace dexorgan {
namespace fs = std::filesystem;
enum class ItemStatus { Movable, SkippedHiddenSystem, SkippedSpecialName, SkippedExecutable, SkippedShortcut,
                        SkippedUnknown, SkippedFolder, SkippedLink, SkippedError };
const char* toString(ItemStatus s);
struct ScanItem {
    fs::path path; std::uintmax_t size = 0; long long mtime = 0;
    ItemStatus status = ItemStatus::SkippedError; Classification cls;
};
struct ScanOptions { bool includeShortcuts = false; std::string rootFolderName = "Folders"; };
// Non-recursive scan of the desktop's top level. Never modifies anything.
std::vector<ScanItem> scanDesktop(const fs::path& desktop, const CategoryRules& rules, const ScanOptions& opt);
long long fileMtime(const fs::path& p);
}
