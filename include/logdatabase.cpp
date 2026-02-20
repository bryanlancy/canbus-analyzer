#include "logdatabase.hpp"
#include <cstring>
#include <ctime>

#if defined(HAVE_SQLITE) && HAVE_SQLITE

namespace {

std::string now_iso8601()
{
    time_t t = time(nullptr);
    struct tm* utc = gmtime(&t);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", utc);
    return buf;
}

}  // namespace

LogDatabase::LogDatabase() : db_(nullptr) {}

LogDatabase::~LogDatabase()
{
    close();
}

bool LogDatabase::open(const std::string& path)
{
    if (db_) return false;
    if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK)
        return false;
    return ensure_tables();
}

void LogDatabase::close()
{
    if (db_) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

bool LogDatabase::ensure_tables()
{
    const char* sessions = R"(
        CREATE TABLE IF NOT EXISTS sessions (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            started_at TEXT NOT NULL,
            ended_at TEXT,
            device_path TEXT,
            note TEXT
        )
    )";
    const char* messages = R"(
        CREATE TABLE IF NOT EXISTS messages (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            session_id INTEGER NOT NULL,
            timestamp_sec REAL NOT NULL,
            can_id INTEGER NOT NULL,
            frame_type INTEGER NOT NULL,
            data_len INTEGER NOT NULL,
            data BLOB,
            FOREIGN KEY (session_id) REFERENCES sessions(id)
        )
    )";
    const char* idx1 = "CREATE INDEX IF NOT EXISTS idx_messages_session_time ON messages(session_id, timestamp_sec)";
    const char* idx2 = "CREATE INDEX IF NOT EXISTS idx_messages_session_can ON messages(session_id, can_id)";

    if (sqlite3_exec(db_, sessions, nullptr, nullptr, nullptr) != SQLITE_OK) return false;
    if (sqlite3_exec(db_, messages, nullptr, nullptr, nullptr) != SQLITE_OK) return false;
    if (sqlite3_exec(db_, idx1, nullptr, nullptr, nullptr) != SQLITE_OK) return false;
    if (sqlite3_exec(db_, idx2, nullptr, nullptr, nullptr) != SQLITE_OK) return false;
    return true;
}

int64_t LogDatabase::create_session(const std::string& device_path)
{
    if (!db_) return -1;
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, "INSERT INTO sessions (started_at, device_path) VALUES (?, ?)", -1, &stmt, nullptr) != SQLITE_OK)
        return -1;
    std::string now = now_iso8601();
    sqlite3_bind_text(stmt, 1, now.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, device_path.c_str(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return -1;
    }
    int64_t id = sqlite3_last_insert_rowid(db_);
    sqlite3_finalize(stmt);
    return id;
}

void LogDatabase::end_session(int64_t session_id)
{
    if (!db_) return;
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, "UPDATE sessions SET ended_at = ? WHERE id = ?", -1, &stmt, nullptr) != SQLITE_OK)
        return;
    std::string now = now_iso8601();
    sqlite3_bind_text(stmt, 1, now.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, session_id);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}

bool LogDatabase::insert_message(int64_t session_id, const can::CanMessage& msg)
{
    if (!db_) return false;
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, "INSERT INTO messages (session_id, timestamp_sec, can_id, frame_type, data_len, data) VALUES (?, ?, ?, ?, ?, ?)", -1, &stmt, nullptr) != SQLITE_OK)
        return false;
    sqlite3_bind_int64(stmt, 1, session_id);
    sqlite3_bind_double(stmt, 2, msg.timestamp);
    sqlite3_bind_int(stmt, 3, static_cast<int>(msg.id));
    sqlite3_bind_int(stmt, 4, msg.frame_type);
    sqlite3_bind_int(stmt, 5, msg.len);
    if (!msg.data.empty())
        sqlite3_bind_blob(stmt, 6, msg.data.data(), static_cast<int>(msg.data.size()), SQLITE_TRANSIENT);
    else
        sqlite3_bind_null(stmt, 6);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

std::vector<SessionRow> LogDatabase::get_sessions()
{
    std::vector<SessionRow> out;
    if (!db_) return out;
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, "SELECT id, started_at, ended_at, device_path, COALESCE(note,'') FROM sessions ORDER BY id DESC", -1, &stmt, nullptr) != SQLITE_OK)
        return out;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        SessionRow r;
        r.id = sqlite3_column_int64(stmt, 0);
        if (sqlite3_column_text(stmt, 1)) r.started_at = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        if (sqlite3_column_text(stmt, 2)) r.ended_at = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        if (sqlite3_column_text(stmt, 3)) r.device_path = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        if (sqlite3_column_text(stmt, 4)) r.note = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        out.push_back(r);
    }
    sqlite3_finalize(stmt);
    return out;
}

std::vector<MessageRow> LogDatabase::get_messages(int64_t session_id, int can_id_filter)
{
    std::vector<MessageRow> out;
    if (!db_) return out;
    sqlite3_stmt* stmt = nullptr;
    const char* sql = can_id_filter >= 0
        ? "SELECT id, session_id, timestamp_sec, can_id, frame_type, data_len, data FROM messages WHERE session_id = ? AND can_id = ? ORDER BY timestamp_sec"
        : "SELECT id, session_id, timestamp_sec, can_id, frame_type, data_len, data FROM messages WHERE session_id = ? ORDER BY timestamp_sec";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return out;
    sqlite3_bind_int64(stmt, 1, session_id);
    if (can_id_filter >= 0)
        sqlite3_bind_int(stmt, 2, can_id_filter);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        MessageRow r;
        r.id = sqlite3_column_int64(stmt, 0);
        r.session_id = sqlite3_column_int64(stmt, 1);
        r.timestamp_sec = sqlite3_column_double(stmt, 2);
        r.can_id = static_cast<uint32_t>(sqlite3_column_int(stmt, 3));
        r.frame_type = static_cast<uint8_t>(sqlite3_column_int(stmt, 4));
        r.data_len = static_cast<uint8_t>(sqlite3_column_int(stmt, 5));
        const void* blob = sqlite3_column_blob(stmt, 6);
        int blob_sz = sqlite3_column_bytes(stmt, 6);
        if (blob && blob_sz > 0) {
            const uint8_t* p = static_cast<const uint8_t*>(blob);
            r.data.assign(p, p + blob_sz);
        }
        out.push_back(r);
    }
    sqlite3_finalize(stmt);
    return out;
}

#else  // stub when SQLite3 not available

LogDatabase::LogDatabase() : db_(nullptr) {}
LogDatabase::~LogDatabase() {}
bool LogDatabase::open(const std::string&) { return false; }
void LogDatabase::close() {}
bool LogDatabase::ensure_tables() { return false; }
int64_t LogDatabase::create_session(const std::string&) { return -1; }
void LogDatabase::end_session(int64_t) {}
bool LogDatabase::insert_message(int64_t, const can::CanMessage&) { return false; }
std::vector<SessionRow> LogDatabase::get_sessions() { return {}; }
std::vector<MessageRow> LogDatabase::get_messages(int64_t, int) { return {}; }

#endif
