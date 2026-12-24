#pragma once
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
namespace fs = std::filesystem;
struct TempDir { fs::path p; TempDir() { p = fs::temp_directory_path() / ("dexo_" + std::to_string(std::random_device{}())); fs::create_directories(p); } ~TempDir() { std::error_code e; fs::remove_all(p, e); } };
inline void touch(const fs::path& p, const std::string& c = "x") { std::ofstream(p, std::ios::binary) << c; }
inline std::string slurp(const fs::path& p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
