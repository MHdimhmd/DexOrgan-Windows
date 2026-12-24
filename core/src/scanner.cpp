#include "dexorgan/scanner.hpp"
#include "dexorgan/platform.hpp"
#include <chrono>
namespace dexorgan {
const char* toString(ItemStatus s) {
    switch (s) {
    case ItemStatus::Movable: return "movable";
    case ItemStatus::SkippedHiddenSystem: return "skipped: hidden/system";
    case ItemStatus::SkippedSpecialName: return "skipped: protected name";
    case ItemStatus::SkippedExecutable: return "skipped: executable/installer/script";
    case ItemStatus::SkippedShortcut: return "skipped: shortcut (opt-in)";
    case ItemStatus::SkippedUnknown: return "skipped: unknown type";
    case ItemStatus::SkippedFolder: return "skipped: folder (never moved)";
    case ItemStatus::SkippedLink: return "skipped: link/reparse point";
    default: return "skipped: error";
    }
}
long long fileMtime(const fs::path& p) {
    std::error_code ec;
    auto t = fs::last_write_time(p, ec);
    if (ec) return 0;
    return (long long)std::chrono::duration_cast<std::chrono::seconds>(t.time_since_epoch()).count();
}
std::vector<ScanItem> scanDesktop(const fs::path& desktop, const CategoryRules& rules, const ScanOptions& opt) {
    std::vector<ScanItem> out;
    std::error_code ec;
    fs::directory_iterator it(desktop, fs::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        ScanItem s; s.path = it->path();
        std::string lname = CategoryRules::lower(s.path.filename().u8string());
        std::error_code e2;
        if (platform::isLinkOrReparse(s.path)) s.status = ItemStatus::SkippedLink;
        else if (it->is_directory(e2)) s.status = ItemStatus::SkippedFolder;
        else if (!it->is_regular_file(e2)) s.status = ItemStatus::SkippedError;
        else if (lname == "desktop.ini" || lname == "thumbs.db" || lname == "~$" || lname.rfind("~$", 0) == 0)
            s.status = ItemStatus::SkippedSpecialName; // also Office lock files
        else if (platform::isHiddenOrSystem(s.path)) s.status = ItemStatus::SkippedHiddenSystem;
        else {
            s.size = it->file_size(e2); s.mtime = fileMtime(s.path);
            Exclusion why;
            auto c = rules.classify(s.path, opt.includeShortcuts, &why);
            if (c) { s.status = ItemStatus::Movable; s.cls = *c; }
            else s.status = why == Exclusion::Executable ? ItemStatus::SkippedExecutable
                          : why == Exclusion::ShortcutNotEnabled ? ItemStatus::SkippedShortcut : ItemStatus::SkippedUnknown;
        }
        out.push_back(std::move(s));
    }
    return out;
}
}
