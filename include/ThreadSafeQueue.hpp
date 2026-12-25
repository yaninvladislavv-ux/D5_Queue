#pragma once
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <vector>

class ThreadSafeQueue {
private:
    std::queue<int> queue_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    bool closed_ = false;

public:
    ThreadSafeQueue() = default;

    void push(int value);
    std::optional<int> try_pop();
    std::optional<int> wait_pop();

    std::size_t size() const;
    bool empty() const;
    std::vector<int> snapshot() const;

    void close();

    void save(const std::string& filename) const;
    void load(const std::string& filename);
};