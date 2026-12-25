#include "ThreadSafeQueue.hpp"

#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>

void parallelDemo() {
    ThreadSafeQueue queue;
    std::vector<int> processed;

    std::thread consumer([&] {
        while (auto value = queue.wait_pop()) {
            processed.push_back(*value);
        }
    });

    std::thread producer1([&] {
        for (int i = 1; i <= 5; ++i) {
            queue.push(i);
        }
    });

    std::thread producer2([&] {
        for (int i = 6; i <= 10; ++i) {
            queue.push(i);
        }
    });

    producer1.join();
    producer2.join();
    queue.close();
    consumer.join();

    std::cout << "Обработано: ";
    for (int value : processed) {
        std::cout << value << ' ';
    }
    std::cout << "\nКоличество: " << processed.size()
              << "\nОсталось в очереди: " << queue.size() << '\n';
}

int main() {
    ThreadSafeQueue queue;

    for (;;) {
        std::cout << "\n=== Потокобезопасная очередь ===\n"
                  << "1. Добавить элемент\n"
                  << "2. Извлечь элемент\n"
                  << "3. Показать очередь\n"
                  << "4. Сохранить в файл\n"
                  << "5. Загрузить из файла\n"
                  << "6. Демонстрация нескольких потоков\n"
                  << "0. Выход\n"
                  << "Выбор: ";

        int choice;
        if (!(std::cin >> choice)) {
            return 0;
        }

        try {
            switch (choice) {
            case 1: {
                int value;
                std::cout << "Число: ";
                if (!(std::cin >> value)) return 1;
                queue.push(value);
                break;
            }
            case 2: {
                auto value = queue.try_pop();
                if (value) {
                    std::cout << "Извлечено: " << *value << '\n';
                } else {
                    std::cout << "Очередь пуста\n";
                }
                break;
            }
            case 3: {
                const auto values = queue.snapshot();
                std::cout << "Начало -> ";
                for (int value : values) {
                    std::cout << value << ' ';
                }
                std::cout << "<- конец (размер: " << values.size() << ")\n";
                break;
            }
            case 4:
            case 5: {
                std::string filename;
                std::cout << "Имя файла: ";
                if (!(std::cin >> filename)) return 1;
                if (choice == 4) {
                    queue.save(filename);
                    std::cout << "Сохранено\n";
                } else {
                    queue.load(filename);
                    std::cout << "Загружено\n";
                }
                break;
            }
            case 6:
                parallelDemo();
                break;
            case 0:
                return 0;
            default:
                std::cout << "Неизвестный пункт меню\n";
                break;
            }
        } catch (const std::exception& e) {
            std::cerr << "Ошибка: " << e.what() << '\n';
        }
    }
}