#pragma once
#include <condition_variable>
#include <deque>
#include <mutex>
#include <optional>
class ThreadSafeFIFOQueue {
    std::mutex mutex_;
    std::condition_variable cv_;
    std::deque<int> queue_;
    bool closed_ = false;
public:
    bool enqueue(int value) {
        { std::lock_guard lock(mutex_); if (closed_) return false; queue_.push_back(value); }
        cv_.notify_one(); return true;
    }
    std::optional<int> dequeue() {
        std::unique_lock lock(mutex_);
        cv_.wait(lock, [&]{ return closed_ || !queue_.empty(); });
        if (queue_.empty()) return std::nullopt;
        int value = queue_.front(); queue_.pop_front(); return value;
    }
    void close() {
        { std::lock_guard lock(mutex_); closed_ = true; }
        cv_.notify_all();
    }
};
