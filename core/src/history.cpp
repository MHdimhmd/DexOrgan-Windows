#include "dexorgan/history.hpp"
#include <sqlite3.h>
#include <stdexcept>
namespace dexorgan {
namespace {
struct Stmt {
    sqlite3_stmt* s = nullptr;
    Stmt(sqlite3* db, const char* sql) {
        if (sqlite3_prepare_v2(db, sql, -1, &s, nullptr) != SQLITE_OK) throw std::runtime_error(sqlite3_errmsg(db));
    }
    ~Stmt() { sqlite3_finalize(s); }
    Stmt& bind(int i, long long v) { sqlite3_bind_int64(s, i, v); return *this; }
    Stmt& bind(int i, const std::string& v) { sqlite3_bind_text(s, i, v.c_str(), -1, SQLITE_TRANSIENT); return *this; }
    bool step() {
        int rc = sqlite3_step(s);
        if (rc == SQLITE_ROW) return true;
        if (rc != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(sqlite3_db_handle(s)));
        return false;
    }
    std::string text(int c) { auto t = sqlite3_column_text(s, c); return t ? (const char*)t : ""; }
    long long i64(int c) { return sqlite3_column_int64(s, c); }
};
}
History::History(const fs::path& dbFile) {
    std::error_code ec;
    if (dbFile.has_parent_path()) fs::create_directories(dbFile.parent_path(), ec);
    if (sqlite3_open(dbFile.u8string().c_str(), &db_) != SQLITE_OK) { sqlite3_close(db_); db_ = nullptr; throw std::runtime_error("cannot open history db"); }
    exec("PRAGMA journal_mode=WAL; PRAGMA synchronous=FULL; PRAGMA foreign_keys=ON;");
    exec("CREATE TABLE IF NOT EXISTS operations(id INTEGER PRIMARY KEY AUTOINCREMENT, plan_id TEXT, created TEXT DEFAULT CURRENT_TIMESTAMP, status TEXT NOT NULL);"
         "CREATE TABLE IF NOT EXISTS moves(id INTEGER PRIMARY KEY AUTOINCREMENT, op_id INTEGER NOT NULL REFERENCES operations(id),"
         " source TEXT NOT NULL, dest TEXT NOT NULL, status TEXT NOT NULL CHECK(status IN('pending','done','failed','reverted')),"
         " created TEXT DEFAULT CURRENT_TIMESTAMP, updated TEXT);"
         "CREATE INDEX IF NOT EXISTS moves_status ON moves(status);");
}
History::~History() { if (db_) sqlite3_close(db_); }
void History::exec(const char* sql) {
    char* err = nullptr;
    if (sqlite3_exec(db_, sql, nullptr, nullptr, &err) != SQLITE_OK) {
        std::string m = err ? err : "sqlite error"; sqlite3_free(err); throw std::runtime_error(m);
    }
}
long long History::beginOperation(const std::string& planId) {
    Stmt(db_, "INSERT INTO operations(plan_id,status) VALUES(?,'running')").bind(1, planId).step();
    return sqlite3_last_insert_rowid(db_);
}
void History::finishOperation(long long op, const std::string& st) {
    Stmt(db_, "UPDATE operations SET status=? WHERE id=?").bind(1, st).bind(2, op).step();
}
// Each statement runs in its own (autocommit) transaction with synchronous=FULL: the pending row is durable
// before the file is touched, and the done row is durable right after.
long long History::addPending(long long op, const fs::path& src, const fs::path& dst) {
    exec("BEGIN IMMEDIATE");
    Stmt(db_, "INSERT INTO moves(op_id,source,dest,status) VALUES(?,?,?,'pending')").bind(1, op).bind(2, src.u8string()).bind(3, dst.u8string()).step();
    long long id = sqlite3_last_insert_rowid(db_);
    exec("COMMIT");
    return id;
}
void History::markDone(long long id, const fs::path& finalDest) {
    exec("BEGIN IMMEDIATE");
    Stmt(db_, "UPDATE moves SET status='done', dest=?, updated=CURRENT_TIMESTAMP WHERE id=?").bind(1, finalDest.u8string()).bind(2, id).step();
    exec("COMMIT");
}
void History::setStatus(long long id, const std::string& st) {
    Stmt(db_, "UPDATE moves SET status=?, updated=CURRENT_TIMESTAMP WHERE id=?").bind(1, st).bind(2, id).step();
}
static std::vector<MoveRecord> readMoves(Stmt& q) {
    std::vector<MoveRecord> v;
    while (q.step()) v.push_back({q.i64(0), q.i64(1), q.text(2), q.text(3), q.text(4), q.text(5)});
    return v;
}
std::vector<MoveRecord> History::moves(long long op) const {
    Stmt q(db_, "SELECT id,op_id,source,dest,status,created FROM moves WHERE op_id=? ORDER BY id");
    q.bind(1, op); return readMoves(q);
}
std::vector<MoveRecord> History::pending() const {
    Stmt q(db_, "SELECT id,op_id,source,dest,status,created FROM moves WHERE status='pending' ORDER BY id");
    return readMoves(q);
}
std::vector<OperationRecord> History::operations() const {
    Stmt q(db_, "SELECT o.id,o.plan_id,o.created,o.status,(SELECT COUNT(*) FROM moves m WHERE m.op_id=o.id) FROM operations o ORDER BY o.id");
    std::vector<OperationRecord> v;
    while (q.step()) v.push_back({q.i64(0), q.text(1), q.text(2), q.text(3), (int)q.i64(4)});
    return v;
}
long long History::latestUndoableOperation() const {
    Stmt q(db_, "SELECT op_id FROM moves WHERE status='done' ORDER BY op_id DESC LIMIT 1");
    return q.step() ? q.i64(0) : 0;
}
}
