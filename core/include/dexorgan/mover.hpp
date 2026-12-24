#pragma once
#include <filesystem>
#include <string>
namespace dexorgan {
namespace fs = std::filesystem;
// "name.ext" -> "name (n).ext"
fs::path numberedName(const fs::path& p, int n);
struct MoveResult { bool ok = false; fs::path finalPath; std::string error; bool crossVolume = false; };
// Moves a regular file into dir under a unique name. Never overwrites. Cross-volume: copy, verify size, delete source;
// on any failure the source is kept and partial copies are removed.
MoveResult moveFileUnique(const fs::path& src, const fs::path& dir, const std::string& preferredName = {});
// Creates dir (and parents) without touching existing folders. Fails if a non-directory occupies the path.
bool ensureDirectory(const fs::path& dir, std::string& err);
}
