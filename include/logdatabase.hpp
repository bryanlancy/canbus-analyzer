#ifndef LOGDATABASE_H
#define LOGDATABASE_H

#include "canmessage.hpp"
#include <cstdint>
#include <string>
#include <vector>

#if defined(HAVE_SQLITE) && HAVE_SQLITE
#include <sqlite3.h>
#endif

struct SessionRow {
    int64_t id;
    std::string started_at;
    std::string ended_at;
    std::string device_path;
    std::string note;
};

struct MessageRow {
    int64_t id;
    int64_t session_id;
    double timestamp_sec;
    uint32_t can_id;
    uint8_t frame_type;
    uint8_t data_len;
    std::vector<uint8_t> data;
};

class LogDatabase
{
public:
    LogDatabase();
    ~LogDatabase();

    bool open(const std::string& path);
    void close();

    int64_t create_session(const std::string& device_path);
    void end_session(int64_t session_id);
    bool insert_message(int64_t session_id, const can::CanMessage& msg);

    std::vector<SessionRow> get_sessions();
    std::vector<MessageRow> get_messages(int64_t session_id, int can_id_filter = -1);

    bool is_open() const { return db_ != nullptr; }

private:
    bool ensure_tables();
#if defined(HAVE_SQLITE) && HAVE_SQLITE
    sqlite3* db_;
#else
    void* db_;
#endif
};

#endif
