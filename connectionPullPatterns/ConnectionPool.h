#ifndef CONNECTIONPOOL_H
#define CONNECTIONPOOL_H

#include <queue>
#include <vector>
#include <mutex>
#include <thread>
#include <chrono>
#include <iostream>
#include <ctime>

#include "OneConnection.h"

// Глобальный мьютекс для вывода
extern std::mutex coutMutex;

class ConnectionPool
{
private:
    static ConnectionPool* instance;
    ConnectionPool();
    ConnectionPool(const ConnectionPool&);
    ConnectionPool& operator=(const ConnectionPool&);

    std::queue<OneConnection*> freeConnections;
    std::vector<OneConnection*> allConnections;

    std::mutex mtx;

    const int MAX_POOL_SIZE = 50;
    const int CONNECTION_TIMEOUT = 30;
    const int IDLE_TIMEOUT = 300;
    const int MIN_POOL_SIZE = 10;

    bool isRunning;
    std::thread validatorThread;

    OneConnection* createConnection();
    bool isConnectionAlive(OneConnection* conn);
    void validatorThreadFunction();

public:
    static ConnectionPool* getInstance();

    void init();
    OneConnection* borrowConnection();
    void returnConnection(OneConnection* conn);
    void shutdown();

    std::queue<OneConnection*>& getFreeConnections();
};

#endif