#pragma once
#include <optional>
#include <string>
#include <vector>
#include <filesystem>
namespace dexorgan {
struct Category { std::string name; std::vector<std::string> subcategories; bool optIn = false; };
struct Classification { std::string category, subcategory; };
enum class Exclusion { None, Executable, Unknown, ShortcutNotEnabled };
struct Rule { std::vector<std::string> extensions; std::vector<std::string> keywords; Classification target; };
class CategoryRules {
public:
    static CategoryRules defaults();
    // Classify a file name. Returns nullopt with reason when it must not be moved.
    std::optional<Classification> classify(const std::filesystem::path& file, bool includeShortcuts, Exclusion* why = nullptr) const;
    const std::vector<Category>& categories() const { return cats_; }
    void addRule(Rule r, bool front = true);
    void addCategory(Category c) { cats_.push_back(std::move(c)); }
    static bool isExecutableExt(const std::string& lowerExt);
    static bool isShortcutExt(const std::string& lowerExt);
    static std::string lower(std::string s);
private:
    std::vector<Category> cats_;
    std::vector<Rule> rules_; // first match wins; keyword rules before plain extension rules
};
}
