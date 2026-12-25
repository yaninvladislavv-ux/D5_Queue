#include "ThreadSafeQueue.hpp"
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <optional>
#include <thread>
#include <vector>

struct Result {
    double seconds;
    bool correct;
};

Result measure(int threadCount, int total) {
    ThreadSafeQueue queue;

    std::vector<std::thread> producers;
    std::vector<std::thread> consumers;
    std::vector<int> counts(threadCount, 0);
    std::vector<std::int64_t> sums(threadCount, 0);

    auto start = std::chrono::steady_clock::now();

    for (int t = 0; t < threadCount; t++) {
        consumers.emplace_back([&, t] {
            while (true) {
                std::optional<int> value = queue.wait_pop();
                if (!value.has_value()) {
                    break;
                }
                counts[t]++;
                sums[t] = sums[t] + *value;
            }
        });
    }

    for (int t = 0; t < threadCount; t++) {
        int begin = total * t / threadCount;
        int end = total * (t + 1) / threadCount;
        
        producers.emplace_back([&, begin, end] {
            for (int i = begin; i < end; i++) {
                queue.push(i);
            }
        });
    }

    for (auto& thread : producers) {
        thread.join();
    }

    queue.close();

    for (auto& thread : consumers) {
        thread.join();
    }

    auto finish = std::chrono::steady_clock::now();
    auto duration = finish - start;
    double seconds = std::chrono::duration<double>(duration).count();

    int processed = 0;
    std::int64_t sum = 0;

    for (int t = 0; t < threadCount; t++) {
        processed = processed + counts[t];
        sum = sum + sums[t];
    }

    std::int64_t expected = static_cast<std::int64_t>(total) * (total - 1) / 2;

    Result result;
    result.seconds = seconds;
    result.correct = true;

    if (processed != total) {
        result.correct = false;
    }

    if (sum != expected) {
        result.correct = false;
    }

    if (!queue.empty()) {
        result.correct = false;
    }

    return result;
}

int main() {
    const int total = 200000;
    const int repetitions = 3;
    int configurations[] = {1, 2, 4, 8};

    std::cout << "producers,consumers,items,runs,avg_ms,"
                 "items_per_second,operations_per_second,valid\n";

    for (int t = 0; t < 4; t++) {
        int threads = configurations[t];
        double seconds = 0;
        
        for (int i = 0; i < repetitions; i++) {
            Result result = measure(threads, total);

            if (!result.correct) {
                std::cerr << "Ошибка проверки под нагрузкой\n";
                return 1;
            }
            seconds = seconds + result.seconds;
        }

        seconds = seconds / repetitions;
        double milliseconds = seconds * 1000;
        double itemsPerSecond = total / seconds;
        double operationsPerSecond = 2.0 * total / seconds;

        std::cout << threads << ',' << threads << ','
                  << total << ',' << repetitions << ','
                  << std::fixed << std::setprecision(2)
                  << milliseconds << ','
                  << itemsPerSecond << ','
                  << operationsPerSecond << ",yes\n";
    }
    return 0;
}