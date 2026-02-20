#ifndef MESSAGE_QUEUE_H
#define MESSAGE_QUEUE_H

#include "canmessage.hpp"
#include <mutex>
#include <queue>
#include <cstdint>

struct QueuedCanMessage {
    can::CanMessage msg;
    int64_t session_id;  // -1 when not logging
};

class MessageQueue
{
public:
    void push(const can::CanMessage& msg, int64_t session_id);
    bool pop(QueuedCanMessage& out);
    bool empty() const;
    size_t size() const;

private:
    mutable std::mutex mutex_;
    std::queue<QueuedCanMessage> queue_;
};

#endif
