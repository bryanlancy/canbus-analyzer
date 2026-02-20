#include "message_queue.hpp"

void MessageQueue::push(const can::CanMessage& msg, int64_t session_id)
{
    std::lock_guard<std::mutex> lock(mutex_);
    queue_.push({msg, session_id});
}

bool MessageQueue::pop(QueuedCanMessage& out)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (queue_.empty()) return false;
    out = queue_.front();
    queue_.pop();
    return true;
}

bool MessageQueue::empty() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.empty();
}

size_t MessageQueue::size() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.size();
}
