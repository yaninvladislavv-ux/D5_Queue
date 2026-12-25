#pragma once
#include "ThreadSafeQueue.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <thread>
#include <vector>

namespace cases {
inline void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template <typename Exception, typename Action>
void requireThrows(Action action) {
    try {
        action();
    } catch (const Exception&) {
        return;
    }
    throw std::runtime_error("Ожидалось указанное исключение");
}

class TempDir {
    std::filesystem::path path_;
public:
    TempDir() {
        const auto token = std::chrono::steady_clock::now().time_since_epoch().count();
        for (int i = 0; i < 100; ++i) {
            path_ = std::filesystem::temp_directory_path() / ("tsq_test_" + std::to_string(token) + "_" + std::to_string(i));
            if (std::filesystem::create_directory(path_)) return;
        }
        throw std::runtime_error("Не удалось создать временную папку");
    }

    ~TempDir() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    std::string file(const std::string& name) const {
        return (path_ / name).string();
    }
};

inline void fifo() {
    ThreadSafeQueue q;
    require(q.empty(), "Новая очередь не пуста");
    require(!q.try_pop(), "Удаление из пустой очереди");
    q.push(10);
    q.push(0);
    q.push(-3);
    require(q.size() == 3, "Неверный размер");
    require(q.snapshot() == std::vector<int>({10, 0, -3}), "Неверная копия");
    require(q.try_pop() == 10, "Нарушение FIFO");
    require(q.try_pop() == 0, "Потерян ноль");
    require(q.try_pop() == -3, "Потеряно отрицательное число");
    require(q.empty(), "Очередь должна стать пустой");
}

inline void waitForPush() {
    ThreadSafeQueue q;
    auto consumer = std::async(std::launch::async, [&] { return q.wait_pop(); });
    const auto waiting = consumer.wait_for(std::chrono::milliseconds(20));
    q.push(42);
    q.close();
    require(consumer.get() == 42, "Потребитель не получил число");
    require(waiting == std::future_status::timeout, "Пустая очередь не должна возвращать результат");
}

inline void closeAndDrain() {
    ThreadSafeQueue q;
    q.push(7);
    q.push(8);
    q.close();
    q.close();
    require(q.wait_pop() == 7, "После close данные должны сохраняться");
    require(q.wait_pop() == 8, "Неверный второй элемент");
    require(!q.wait_pop(), "Закрытая пустая очередь должна завершить ожидание");
    requireThrows<std::logic_error>([&] { q.push(9); });
}

inline void closeWakesAll() {
    ThreadSafeQueue q;
    auto a = std::async(std::launch::async, [&] { return q.wait_pop(); });
    auto b = std::async(std::launch::async, [&] { return q.wait_pop(); });
    q.close();
    require(!a.get() && !b.get(), "Не все ожидающие были освобождены");
}

inline void saveLoad() {
    TempDir dir;
    ThreadSafeQueue a, b;
    a.push(std::numeric_limits<int>::min());
    a.push(0);
    a.push(std::numeric_limits<int>::max());
    const auto file = dir.file("queue.txt");
    a.save(file);
    b.push(100);
    b.load(file);
    require(a.snapshot() == b.snapshot(), "Сохранённые данные отличаются");
    require(a.size() == 3, "Сохранение изменило исходную очередь");
    ThreadSafeQueue empty;
    empty.save(file);
    b.load(file);
    require(b.empty(), "Загрузка пустой очереди не работает");
}

inline void badFile() {
    TempDir dir;
    const auto file = dir.file("bad.txt");
    ThreadSafeQueue q;
    q.push(99);
    for (const char* data : {"WRONG\n1\n5\n", "TSQ1\n-1\n", "TSQ1\n2\n1\n",
                             "TSQ1\n1\nabc\n", "TSQ1\n1\n99999999999999\n",
                             "TSQ1\n1\n5 extra\n"}) {
        std::ofstream(file) << data;
        requireThrows<std::runtime_error>([&] { q.load(file); });
        require(q.snapshot() == std::vector<int>({99}), "Неудачная загрузка изменила очередь");
    }
    requireThrows<std::runtime_error>([&] { q.load(dir.file("missing.txt")); });
    requireThrows<std::runtime_error>([&] { q.save(dir.file("missing/sub.txt")); });
}

inline void loadWakesConsumer() {
    TempDir dir;
    const auto file = dir.file("valid.txt");
    std::ofstream(file) << "TSQ1\n1\n123\n";
    ThreadSafeQueue q;
    auto consumer = std::async(std::launch::async, [&] { return q.wait_pop(); });
    q.load(file);
    const auto ready = consumer.wait_for(std::chrono::seconds(2));
    q.close();
    require(consumer.get() == 123, "Загруженное число не доставлено");
    require(ready == std::future_status::ready, "Загрузка не разбудила потребителя");
    requireThrows<std::logic_error>([&] { q.load(file); });
}

inline void manyProducersConsumers() {
    constexpr int n = 4;
    constexpr int perProducer = 3000;
    ThreadSafeQueue q;
    std::vector<std::thread> producers, consumers;
    std::vector<std::vector<int>> results(n);

    for (int t = 0; t < n; ++t) {
        consumers.emplace_back([&, t] {
            while (auto value = q.wait_pop()) results[t].push_back(*value);
        });
    }
    for (int t = 0; t < n; ++t) {
        producers.emplace_back([&, t] {
            for (int i = 0; i < perProducer; ++i) q.push(t * perProducer + i);
        });
    }
    for (auto& t : producers) t.join();
    q.close();
    for (auto& t : consumers) t.join();

    std::vector<int> all;
    for (const auto& values : results) {
        all.insert(all.end(), values.begin(), values.end());
    }
    std::sort(all.begin(), all.end());
    std::vector<int> expected(n * perProducer);
    std::iota(expected.begin(), expected.end(), 0);
    require(all == expected, "Под нагрузкой потеряны или продублированы элементы");
    require(q.empty(), "После обработки очередь не пуста");
    }
}
