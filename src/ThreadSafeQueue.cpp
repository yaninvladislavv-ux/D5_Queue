#include "ThreadSafeQueue.hpp"
#include <fstream>
#include <stdexcept>

void ThreadSafeQueue::push(int value) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) {
            throw std::logic_error("Очередь закрыта");
        }
        queue_.push(value);
    }
    cv_.notify_one();
}

std::optional<int> ThreadSafeQueue::try_pop() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (queue_.empty()) {
        return std::nullopt;
    }
    int value = queue_.front();
    queue_.pop();
    return value;
}

std::optional<int> ThreadSafeQueue::wait_pop() {
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock, [this] {
        return !queue_.empty() || closed_;
    });

    if (queue_.empty()) {
        return std::nullopt;
    }
    int value = queue_.front();
    queue_.pop();
    return value;
}

std::size_t ThreadSafeQueue::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.size();
}

bool ThreadSafeQueue::empty() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.empty();
}

std::vector<int> ThreadSafeQueue::snapshot() const {
    std::queue<int> copy;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        copy = queue_;
    }

    std::vector<int> values;
    values.reserve(copy.size());
    while (!copy.empty()) {
        values.push_back(copy.front());
        copy.pop();
    }
    return values;
}

void ThreadSafeQueue::close() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
    }
    cv_.notify_all();
}

void ThreadSafeQueue::save(const std::string& filename) const {
    const std::vector<int> values = snapshot();
    std::ofstream out(filename);
    if (!out) {
        throw std::runtime_error("Не удалось открыть файл для записи");
    }

    out << "TSQ1\n" << values.size() << '\n';
    for (int value : values) {
        out << value << '\n';
    }
    out.close();
    if (!out) {
        throw std::runtime_error("Ошибка записи файла");
    }
}

void ThreadSafeQueue::load(const std::string& filename) {
    std::ifstream in(filename);
    if (!in) {
        throw std::runtime_error("Не удалось открыть файл для чтения");
    }

    std::string magic;
    long long count = 0;
    if (!(in >> magic >> count) || magic != "TSQ1" || count < 0) {
        throw std::runtime_error("Некорректный заголовок файла");
    }

    std::queue<int> temporary;
    for (long long i = 0; i < count; ++i) {
        int value;
        if (!(in >> value)) {
            throw std::runtime_error("Некорректное содержимое файла");
        }
        temporary.push(value);
    }
    in >> std::ws;
    if (in.bad() || !in.eof()) {
        throw std::runtime_error("Лишние данные или ошибка чтения");
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) {
            throw std::logic_error("Очередь закрыта");
        }
        queue_.swap(temporary);
    }
    cv_.notify_all();
}