#include "ConnectionPool.h"

std::mutex coutMutex;

ConnectionPool* ConnectionPool::instance = nullptr;

void safePrint(const std::string& msg)
{
    coutMutex.lock();
    std::cout << msg << std::endl;
    coutMutex.unlock();
}

ConnectionPool::ConnectionPool()
{
    this->isRunning = true;
    safePrint("Создан объект ConnectionPool");
}

ConnectionPool* ConnectionPool::getInstance()
{
    if (ConnectionPool::instance == nullptr)
    {
        ConnectionPool::instance = new ConnectionPool();
    }
    return ConnectionPool::instance;
}

OneConnection* ConnectionPool::createConnection()
{
    static int nextId = 1;
    int newId = nextId;
    ++nextId;

    OnlyOneConnection* rawConn = new OnlyOneConnection(newId);
    OneConnection* wrappedConn = new OneConnection(rawConn, this);

    return wrappedConn;
}

bool ConnectionPool::isConnectionAlive(OneConnection* conn)
{
    if (conn == nullptr)
    {
        return false;
    }
    OnlyOneConnection* rawConn = conn->getRealConnection();
    if (rawConn == nullptr)
    {
        return false;
    }
    return rawConn->getIsAlive() && rawConn->getIsOpen();
}

void ConnectionPool::init()
{
    this->mtx.lock();

    safePrint("Инициализация пула...");

    for (int i = 0; i < this->MAX_POOL_SIZE; ++i)
    {
        OneConnection* conn = this->createConnection();
        this->freeConnections.push(conn);
        this->allConnections.push_back(conn);
    }

    safePrint("Создано " + std::to_string(this->MAX_POOL_SIZE) + " соединений");

    this->validatorThread = std::thread(&ConnectionPool::validatorThreadFunction, this);
    this->validatorThread.detach();

    safePrint("Запущен фоновый валидатор");

    this->mtx.unlock();
}

OneConnection* ConnectionPool::borrowConnection()
{
    this->mtx.lock();

    if (!this->freeConnections.empty())
    {
        OneConnection* conn = this->freeConnections.front();
        this->freeConnections.pop();

        conn->setUsed(true);

        if (!this->isConnectionAlive(conn))
        {
            safePrint("Соединение №" + std::to_string(conn->getId()) + " упало! Пересоздаём...");
            conn->realClose();
            delete conn;

            OneConnection* newConn = this->createConnection();
            safePrint("Создано новое соединение №" + std::to_string(newConn->getId()));
            newConn->setUsed(true);
            conn = newConn;
        }

        conn->setLastUsedTime(std::time(nullptr));
        safePrint("Выдано соединение №" + std::to_string(conn->getId()));

        this->mtx.unlock();
        return conn;
    }

    safePrint("Нет свободных соединений. Поток засыпает на 30 секунд...");
    this->mtx.unlock();

    std::this_thread::sleep_for(std::chrono::seconds(30));

    safePrint("Поток проснулся. Пробуем снова...");
    return this->borrowConnection();
}

void ConnectionPool::returnConnection(OneConnection* conn)
{
    if (conn == nullptr)
    {
        safePrint("Попытка вернуть null-соединение");
        return;
    }

    this->mtx.lock();

    conn->setUsed(false);

    if (!this->isConnectionAlive(conn))
    {
        safePrint("Соединение №" + std::to_string(conn->getId()) + " мертво! Удаляем и создаём новое...");
        conn->realClose();
        delete conn;

        OneConnection* newConn = this->createConnection();
        safePrint("Создано новое соединение №" + std::to_string(newConn->getId()) + " вместо мертвого");
        this->freeConnections.push(newConn);

        this->mtx.unlock();
        return;
    }

    if (conn->isInTransaction())
    {
        safePrint("ОШИБКА: Соединение №" + std::to_string(conn->getId()) + " в транзакции!");
        safePrint("НЕ ВОЗВРАЩАЕМ в пул до завершения транзакции");
        this->mtx.unlock();
        return;
    }

    conn->setLastUsedTime(std::time(nullptr));
    conn->setClosed(false);
    this->freeConnections.push(conn);
    safePrint("Возвращено соединение №" + std::to_string(conn->getId()));

    this->mtx.unlock();
}

void ConnectionPool::shutdown()
{
    safePrint("Завершение работы пула...");
    this->isRunning = false;

    this->mtx.lock();

    for (int i = 0; i < this->allConnections.size(); ++i)
    {
        OneConnection* conn = this->allConnections[i];
        if (conn != nullptr)
        {
            conn->realClose();
            delete conn;
        }
    }

    while (!this->freeConnections.empty())
    {
        this->freeConnections.pop();
    }

    this->allConnections.clear();
    safePrint("Все соединения закрыты");

    this->mtx.unlock();
}

std::queue<OneConnection*>& ConnectionPool::getFreeConnections()
{
    return this->freeConnections;
}

void ConnectionPool::validatorThreadFunction()
{
    while (this->isRunning)
    {
        std::this_thread::sleep_for(std::chrono::seconds(30));

        this->mtx.lock();

        safePrint("\n=== ВАЛИДАТОР ПРОВЕРЯЕТ ПУЛ ===");
        int queueSize = this->freeConnections.size();
        int totalSize = this->allConnections.size();
        safePrint("Свободных: " + std::to_string(queueSize) + ", Всего: " + std::to_string(totalSize));

        std::queue<OneConnection*> aliveConnections;

        while (!this->freeConnections.empty())
        {
            OneConnection* conn = this->freeConnections.front();
            this->freeConnections.pop();

            if (conn->isUse())
            {
                safePrint("Соединение №" + std::to_string(conn->getId()) + " используется, пропускаем");
                aliveConnections.push(conn);
                continue;
            }

            if (!this->isConnectionAlive(conn))
            {
                safePrint("Соединение №" + std::to_string(conn->getId()) + " мертво! Закрываем...");
                conn->realClose();
                
                continue;
            }

            long long currentTime = std::time(nullptr);
            long long idleTime = currentTime - conn->getLastUsedTime();

            if (idleTime > this->IDLE_TIMEOUT)
            {
                if (aliveConnections.size() >= this->MIN_POOL_SIZE)
                {
                    safePrint("Соединение №" + std::to_string(conn->getId())
                        + " простаивает " + std::to_string(idleTime)
                        + " сек (> " + std::to_string(this->IDLE_TIMEOUT) + "). Закрываем!");
                    conn->realClose();
                    continue;
                }
                else
                {
                    safePrint("Соединение №" + std::to_string(conn->getId())
                        + " простаивает, но оставляем (минимум "
                        + std::to_string(this->MIN_POOL_SIZE) + ")");
                }
            }

            aliveConnections.push(conn);
        }

        this->freeConnections = aliveConnections;

        while (this->freeConnections.size() < this->MIN_POOL_SIZE)
        {
            if (this->allConnections.size() >= this->MAX_POOL_SIZE)
            {
                safePrint("Достигнут максимум (" + std::to_string(this->MAX_POOL_SIZE)
                    + "), не можем создать больше");
                break;
            }

            OneConnection* conn = this->createConnection();
            this->freeConnections.push(conn);
            this->allConnections.push_back(conn);
            safePrint("Создано дополнительное соединение №" + std::to_string(conn->getId())
                + " (добивка до " + std::to_string(this->MIN_POOL_SIZE) + ")");
        }

        safePrint("=== ВАЛИДАТОР ЗАКОНЧИЛ РАБОТУ ===\n");

        this->mtx.unlock();
    }
}