#include "dexorgan/categories.hpp"
#include <algorithm>
#include <cctype>
namespace dexorgan {
std::string CategoryRules::lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    return s;
}
bool CategoryRules::isExecutableExt(const std::string& e) {
    static const char* x[] = {".exe", ".msi", ".dll", ".sys", ".bat", ".cmd", ".ps1", ".com", ".scr",
                              ".vbs", ".vbe", ".js", ".jse", ".wsf", ".wsh", ".msp", ".cpl", ".reg", ".appx", ".msix"};
    for (auto* s : x) if (e == s) return true;
    return false;
}
bool CategoryRules::isShortcutExt(const std::string& e) { return e == ".lnk" || e == ".url"; }
void CategoryRules::addRule(Rule r, bool front) {
    for (auto& e : r.extensions) e = lower(e);
    for (auto& k : r.keywords) k = lower(k);
    if (front) rules_.insert(rules_.begin(), std::move(r)); else rules_.push_back(std::move(r));
}
CategoryRules CategoryRules::defaults() {
    CategoryRules c;
    c.cats_ = {{"Media", {"Photos", "Videos", "Music"}},
               {"Documents", {"PDF", "Text", "Other Documents"}},
               {"Office", {"Word", "Excel", "PowerPoint"}},
               {"Programming", {"Source Code", "Development Tools", "Projects"}},
               {"University", {"Notes", "Books", "Assignments", "Research"}},
               {"Applications", {"Installers", "Shortcuts"}, true},
               {"Archives", {"ZIP", "RAR", "7Z"}},
               {"Other", {"Unknown Files"}}};
    auto R = [&](std::vector<std::string> ext, std::string cat, std::string sub, std::vector<std::string> kw = {}) {
        c.addRule({std::move(ext), std::move(kw), {std::move(cat), std::move(sub)}}, false);
    };
    const std::vector<std::string> docs = {".pdf", ".doc", ".docx", ".txt", ".md", ".rtf", ".odt", ".ppt", ".pptx", ".epub"};
    // Keyword rules (University) take precedence for document-like files.
    R(docs, "University", "Assignments", {"assignment", "homework", "hw_", "lab report", "coursework"});
    R(docs, "University", "Research", {"research", "thesis", "paper", "dissertation"});
    R(docs, "University", "Notes", {"lecture", "notes", "lesson"});
    R({".epub", ".mobi", ".djvu"}, "University", "Books");
    R({".jpg", ".jpeg", ".png", ".gif", ".bmp", ".webp", ".heic", ".tif", ".tiff", ".raw", ".svg"}, "Media", "Photos");
    R({".mp4", ".mkv", ".avi", ".mov", ".wmv", ".webm", ".m4v"}, "Media", "Videos");
    R({".mp3", ".wav", ".flac", ".aac", ".ogg", ".m4a", ".wma"}, "Media", "Music");
    R({".pdf"}, "Documents", "PDF");
    R({".txt", ".md", ".log", ".csv"}, "Documents", "Text");
    R({".rtf", ".odt", ".ods", ".odp", ".xps"}, "Documents", "Other Documents");
    R({".doc", ".docx", ".dotx"}, "Office", "Word");
    R({".xls", ".xlsx", ".xlsm"}, "Office", "Excel");
    R({".ppt", ".pptx"}, "Office", "PowerPoint");
    R({".c", ".cpp", ".cc", ".h", ".hpp", ".cs", ".java", ".py", ".rs", ".go", ".ts", ".html", ".css", ".json",
       ".xml", ".yaml", ".yml", ".sql", ".kt", ".swift", ".rb", ".php"}, "Programming", "Source Code");
    R({".sln", ".vcxproj", ".csproj", ".code-workspace"}, "Programming", "Projects");
    R({".zip"}, "Archives", "ZIP");
    R({".rar"}, "Archives", "RAR");
    R({".7z"}, "Archives", "7Z");
    return c;
}
std::optional<Classification> CategoryRules::classify(const std::filesystem::path& file, bool includeShortcuts, Exclusion* why) const {
    auto set = [&](Exclusion e) { if (why) *why = e; };
    set(Exclusion::None);
    std::string ext = lower(file.extension().u8string());
    std::string stem = lower(file.stem().u8string());
    if (isExecutableExt(ext)) { set(Exclusion::Executable); return std::nullopt; }
    if (isShortcutExt(ext)) {
        if (!includeShortcuts) { set(Exclusion::ShortcutNotEnabled); return std::nullopt; }
        return Classification{"Applications", "Shortcuts"};
    }
    if (ext.empty()) { set(Exclusion::Unknown); return std::nullopt; }
    for (const auto& r : rules_) {
        if (std::find(r.extensions.begin(), r.extensions.end(), ext) == r.extensions.end()) continue;
        if (!r.keywords.empty()) {
            bool hit = false;
            for (auto& k : r.keywords) if (stem.find(k) != std::string::npos) { hit = true; break; }
            if (!hit) continue;
        }
        return r.target;
    }
    set(Exclusion::Unknown); // unknown extensions are never moved
    return std::nullopt;
}
}
