#ifndef ONECONNECTION_H
#define ONECONNECTION_H

#include <string>
#include <iostream>
#include <ctime>

class ConnectionPool;
#include "OnlyOneConnection.h"

class OneConnection
{
private:
    OnlyOneConnection* realConnection;
    ConnectionPool* pool;
    long long lastUsedTime;
    bool inTransaction;
    bool isClosed;
    bool isUsed;
    bool isRealClosed;

public:
    OneConnection(OnlyOneConnection* conn, ConnectionPool* p);
    ~OneConnection();
    void query(const std::string& sql);
    void close();
    void realClose();
    void setInTransaction(bool value);
    bool isInTransaction() const;
    void setLastUsedTime(long long time);
    long long getLastUsedTime() const;
    bool isClose() const;
    void setClosed(bool value);
    void setUsed(bool value);
    bool isUse() const;
    OnlyOneConnection* getRealConnection() const;
    int getId() const;
};

#endif