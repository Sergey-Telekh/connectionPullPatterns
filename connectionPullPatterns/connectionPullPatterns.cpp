#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <Windows.h>

#include "ConnectionPool.h"

int main()
{
    SetConsoleOutputCP(1251);
    std::cout << "=== ЗАПУСК ПРОГРАММЫ ===" << std::endl;

    ConnectionPool* pool = ConnectionPool::getInstance();
    pool->init();

    std::cout << "Пул инициализирован. Начинаем тест..." << std::endl;
    std::cout << "========================================" << std::endl;

    std::this_thread::sleep_for(std::chrono::seconds(1));

    std::vector<std::thread> threads;

    for (int i = 0; i < 5; ++i)
    {
        threads.push_back(std::thread([pool, i]()
            {
                std::string msg = "Поток " + std::to_string(i) + " пытается получить соединение...";
                std::cout << msg << std::endl;

                OneConnection* conn = pool->borrowConnection();

                if (conn == nullptr)
                {
                    std::cout << "Поток " << i << " НЕ получил соединение (таймаут)!" << std::endl;
                    return;
                }

                std::cout << "Поток " << i << " получил соединение №" << conn->getId() << std::endl;

                for (int j = 0; j < 5; ++j)
                {
                    conn->query("SELECT * FROM users WHERE id = " + std::to_string(j));
                    std::this_thread::sleep_for(std::chrono::seconds(20));
                }

                conn->close();
                std::cout << "Поток " << i << " вернул соединение" << std::endl;
            }));
    }

    for (auto& t : threads)
    {
        t.join();
    }

    std::cout << "========================================" << std::endl;
    std::cout << "Все потоки завершили работу" << std::endl;

    pool->shutdown();

    std::cout << "=== ПРОГРАММА ЗАВЕРШЕНА ===" << std::endl;

    return 0;
}