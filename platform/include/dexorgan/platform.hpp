#pragma once
#include <filesystem>
#include <string>
namespace dexorgan::platform {
namespace fs = std::filesystem;
// Real user Desktop. Windows: SHGetKnownFolderPath(FOLDERID_Desktop) (follows OneDrive redirection).
// Env DEXORGAN_DESKTOP overrides (tests / advanced use).
fs::path desktopPath();
// Per-user application data dir for DexOrgan (history DB, plans).
fs::path appDataDir();
// Hidden or system attribute (Windows attributes; POSIX: leading dot).
bool isHiddenOrSystem(const fs::path& p);
// Reparse point / symlink: never touched.
bool isLinkOrReparse(const fs::path& p);
enum class RenameResult { Ok, TargetExists, CrossDevice, Error };
// Atomic rename that fails if target exists (never replaces).
RenameResult renameNoReplace(const fs::path& from, const fs::path& to, std::string& err);
}
