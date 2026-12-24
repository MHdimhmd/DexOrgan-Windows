#include "dexorgan/platform.hpp"
#include <windows.h>
#include <shlobj.h>
#include <knownfolders.h>
#include <cstdlib>
namespace dexorgan::platform {
static fs::path envPath(const wchar_t* name) {
    wchar_t* v = nullptr; size_t n = 0;
    if (_wdupenv_s(&v, &n, name) == 0 && v) { fs::path p(v); free(v); return p; }
    return {};
}
static fs::path knownFolder(REFKNOWNFOLDERID id) {
    PWSTR raw = nullptr; fs::path out;
    if (SUCCEEDED(SHGetKnownFolderPath(id, KF_FLAG_DEFAULT, nullptr, &raw)) && raw) out = raw;
    if (raw) CoTaskMemFree(raw);
    return out;
}
fs::path desktopPath() {
    auto o = envPath(L"DEXORGAN_DESKTOP");
    if (!o.empty()) return o;
    return knownFolder(FOLDERID_Desktop); // honours OneDrive "Known Folder Move" redirection
}
fs::path appDataDir() {
    auto o = envPath(L"DEXORGAN_DATA");
    if (!o.empty()) return o;
    auto base = knownFolder(FOLDERID_LocalAppData);
    return base / L"XEVR" / L"DexOrgan";
}
bool isHiddenOrSystem(const fs::path& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    if (a == INVALID_FILE_ATTRIBUTES) return true; // unknown => treat as unsafe
    return (a & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) != 0;
}
bool isLinkOrReparse(const fs::path& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    if (a == INVALID_FILE_ATTRIBUTES) return true;
    // Note: OneDrive cloud placeholders are reparse points too; treated as unsafe for Stage 1.
    return (a & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
}
RenameResult renameNoReplace(const fs::path& from, const fs::path& to, std::string& err) {
    // No MOVEFILE_REPLACE_EXISTING, no MOVEFILE_COPY_ALLOWED: fails on existing target / other volume.
    if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH)) return RenameResult::Ok;
    DWORD e = GetLastError();
    if (e == ERROR_ALREADY_EXISTS || e == ERROR_FILE_EXISTS) return RenameResult::TargetExists;
    if (e == ERROR_NOT_SAME_DEVICE) return RenameResult::CrossDevice;
    err = "MoveFileExW error " + std::to_string(e);
    return RenameResult::Error;
}
}
