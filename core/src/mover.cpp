#include "dexorgan/mover.hpp"
#include "dexorgan/platform.hpp"
namespace dexorgan {
fs::path numberedName(const fs::path& p, int n) {
    if (n <= 0) return p;
    return fs::u8path(p.stem().u8string() + " (" + std::to_string(n) + ")" + p.extension().u8string());
}
bool ensureDirectory(const fs::path& dir, std::string& err) {
    std::error_code ec;
    if (fs::is_directory(dir, ec)) return true;
    if (fs::exists(fs::symlink_status(dir, ec))) { err = "path exists and is not a directory: " + dir.u8string(); return false; }
    fs::create_directories(dir, ec); // only creates missing components; never alters existing folders
    if (ec || !fs::is_directory(dir)) { err = "cannot create " + dir.u8string() + ": " + ec.message(); return false; }
    return true;
}
static bool copyVerifyDelete(const fs::path& src, const fs::path& dst, std::string& err, bool& exists) {
    std::error_code ec;
    exists = false;
    auto srcSize = fs::file_size(src, ec);
    if (ec) { err = "stat source: " + ec.message(); return false; }
    // copy_options::none => fails if destination exists (never overwrite)
    if (!fs::copy_file(src, dst, fs::copy_options::none, ec)) {
        if (fs::exists(dst)) { exists = true; return false; }
        err = "copy failed: " + ec.message(); return false;
    }
    auto dstSize = fs::file_size(dst, ec);
    if (ec || dstSize != srcSize) {
        fs::remove(dst, ec); err = "verification failed (size mismatch); source kept"; return false;
    }
    if (!fs::remove(src, ec) || ec) {
        fs::remove(dst, ec); err = "could not remove source after copy; copy removed, source kept"; return false;
    }
    return true;
}
MoveResult moveFileUnique(const fs::path& src, const fs::path& dir, const std::string& preferredName) {
    MoveResult r;
    std::error_code ec;
    if (!fs::is_regular_file(fs::symlink_status(src, ec))) { r.error = "source is not a regular file"; return r; }
    if (!ensureDirectory(dir, r.error)) return r;
    fs::path name = preferredName.empty() ? src.filename() : fs::u8path(preferredName);
    for (int n = 0; n < 10000; ++n) {
        fs::path cand = dir / numberedName(name, n);
        if (fs::exists(fs::symlink_status(cand, ec))) continue;
        std::string err;
        auto rr = platform::renameNoReplace(src, cand, err);
        if (rr == platform::RenameResult::Ok) { r.ok = true; r.finalPath = cand; return r; }
        if (rr == platform::RenameResult::TargetExists) continue; // race: someone created it
        if (rr == platform::RenameResult::CrossDevice) {
            r.crossVolume = true; bool exists = false;
            if (copyVerifyDelete(src, cand, err, exists)) { r.ok = true; r.finalPath = cand; return r; }
            if (exists) continue;
        }
        r.error = err; return r;
    }
    r.error = "no free unique name"; return r;
}
}
