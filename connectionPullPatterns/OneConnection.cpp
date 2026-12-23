#include "OneConnection.h"
#include "ConnectionPool.h"

OneConnection::OneConnection(OnlyOneConnection* conn, ConnectionPool* p)
{
    this->realConnection = conn;
    this->pool = p;
    this->lastUsedTime = 0;
    this->inTransaction = false;
    this->isClosed = false;
    this->isUsed = false;
    this->isRealClosed = false;
    std::cout << "Создана обёртка для соединения №" << this->getId() << std::endl;
}

OneConnection::~OneConnection()
{
   
    if (this->realConnection != nullptr && !this->isRealClosed)
    {
        
        delete this->realConnection;
        this->realConnection = nullptr;
        this->isRealClosed = true;
    }
}

void OneConnection::query(const std::string& sql)
{
    if (this->isClosed)
    {
        std::cout << "ОШИБКА: Обёртка для соединения №" << this->getId() << " закрыта!" << std::endl;
        return;
    }
    if (this->realConnection == nullptr)
    {
        std::cout << "ОШИБКА: Реальное соединение отсутствует!" << std::endl;
        return;
    }
    this->realConnection->query(sql);
}

void OneConnection::close()
{
    if (this->isClosed)
    {
        std::cout << "Обёртка для соединения №" << this->getId() << " уже закрыта" << std::endl;
        return;
    }
    std::cout << "Обёртка для соединения №" << this->getId() << " закрывается (возврат в пул)" << std::endl;
    if (this->inTransaction)
    {
        std::cout << "ОШИБКА: Соединение №" << this->getId() << " в транзакции!" << std::endl;
        std::cout << "НЕ ВОЗВРАЩАЕМ в пул до завершения транзакции" << std::endl;
        return;
    }
    this->isClosed = true;
    if (this->pool != nullptr)
    {
        this->pool->returnConnection(this);
    }
    else
    {
        std::cout << "ОШИБКА: Пул не задан!" << std::endl;
    }
}

void OneConnection::realClose()
{
   
    if (this->isRealClosed)
    {
        return;
    }

    this->isClosed = true;
    this->isRealClosed = true;

    if (this->realConnection != nullptr)
    {
        this->realConnection->close();
        delete this->realConnection;
        this->realConnection = nullptr;
    }
}

void OneConnection::setInTransaction(bool value)
{
    this->inTransaction = value;
    std::cout << "Соединение №" << this->getId()
        << (value ? " ВОШЛО в транзакцию" : " ВЫШЛО из транзакции") << std::endl;
}

bool OneConnection::isInTransaction() const
{
    return this->inTransaction;
}

void OneConnection::setLastUsedTime(long long time)
{
    this->lastUsedTime = time;
}

long long OneConnection::getLastUsedTime() const
{
    return this->lastUsedTime;
}

bool OneConnection::isClose() const
{
    return this->isClosed;
}

void OneConnection::setClosed(bool value)
{
    this->isClosed = value;
}

void OneConnection::setUsed(bool value)
{
    this->isUsed = value;
}

bool OneConnection::isUse() const
{
    return this->isUsed;
}

OnlyOneConnection* OneConnection::getRealConnection() const
{
    return this->realConnection;
}


int OneConnection::getId() const
{
    if (this->realConnection != nullptr)
    {
        return this->realConnection->getId();
    }
    return -1;
}