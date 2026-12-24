#pragma once
#include <filesystem>
#include <memory>
#include <string>
#include <vector>
struct sqlite3;
namespace dexorgan {
namespace fs = std::filesystem;
struct MoveRecord { long long id = 0, opId = 0; std::string source, dest, status, created; };
struct OperationRecord { long long id = 0; std::string planId, created, status; int moves = 0; };
class History {
public:
    explicit History(const fs::path& dbFile);
    ~History();
    History(const History&) = delete; History& operator=(const History&) = delete;
    bool ok() const { return db_ != nullptr; }
    long long beginOperation(const std::string& planId);
    void finishOperation(long long opId, const std::string& status);
    long long addPending(long long opId, const fs::path& src, const fs::path& intendedDest);
    void markDone(long long moveId, const fs::path& finalDest);
    void setStatus(long long moveId, const std::string& status);
    std::vector<MoveRecord> moves(long long opId) const;
    std::vector<MoveRecord> pending() const;
    std::vector<OperationRecord> operations() const;
    long long latestUndoableOperation() const;
private:
    void exec(const char* sql);
    sqlite3* db_ = nullptr;
};
}
