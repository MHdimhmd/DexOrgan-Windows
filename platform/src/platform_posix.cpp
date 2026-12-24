#include "dexorgan/platform.hpp"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <sys/syscall.h>
#ifndef RENAME_NOREPLACE
#define RENAME_NOREPLACE (1 << 0)
#endif
namespace dexorgan::platform {
fs::path desktopPath() {
    if (const char* d = std::getenv("DEXORGAN_DESKTOP")) return fs::path(d);
    const char* h = std::getenv("HOME");
    return fs::path(h ? h : ".") / "Desktop";
}
fs::path appDataDir() {
    if (const char* d = std::getenv("DEXORGAN_DATA")) return fs::path(d);
    const char* h = std::getenv("HOME");
    return fs::path(h ? h : ".") / ".local/share/dexorgan";
}
bool isHiddenOrSystem(const fs::path& p) {
    auto n = p.filename().string();
    return !n.empty() && n[0] == '.';
}
bool isLinkOrReparse(const fs::path& p) {
    std::error_code ec;
    return fs::is_symlink(fs::symlink_status(p, ec));
}
RenameResult renameNoReplace(const fs::path& from, const fs::path& to, std::string& err) {
#ifdef SYS_renameat2
    long r = syscall(SYS_renameat2, AT_FDCWD, from.c_str(), AT_FDCWD, to.c_str(), RENAME_NOREPLACE);
    if (r == 0) return RenameResult::Ok;
    int e = errno;
    if (e == EEXIST) return RenameResult::TargetExists;
    if (e == EXDEV) return RenameResult::CrossDevice;
    if (e != ENOSYS && e != EINVAL) { err = std::strerror(e); return RenameResult::Error; }
#endif
    // Fallback: link() fails atomically if target exists, then unlink source.
    if (::link(from.c_str(), to.c_str()) != 0) {
        int e2 = errno;
        if (e2 == EEXIST) return RenameResult::TargetExists;
        if (e2 == EXDEV) return RenameResult::CrossDevice;
        err = std::strerror(e2); return RenameResult::Error;
    }
    ::unlink(from.c_str());
    return RenameResult::Ok;
}
}
