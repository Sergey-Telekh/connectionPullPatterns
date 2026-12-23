#include "OnlyOneConnection.h"

OnlyOneConnection::OnlyOneConnection(int newId)
{
    this->id = newId;
    this->isOpen = true;
    this->isAlive = true;
    std::cout << "Создано соединение №" << this->id << std::endl;
}

OnlyOneConnection::~OnlyOneConnection()
{
    std::cout << "Уничтожено соединение №" << this->id << std::endl;
}

void OnlyOneConnection::query(const std::string& sql)
{
    if (!this->isOpen)
    {
        std::cout << "ОШИБКА: Соединение №" << this->id << " закрыто!" << std::endl;
        return;
    }
    if (!this->isAlive)
    {
        std::cout << "ОШИБКА: Соединение №" << this->id << " упало!" << std::endl;
        return;
    }
    std::cout << "Соединение №" << this->id << " выполняет запрос: " << sql << std::endl;
}

void OnlyOneConnection::close()
{
    if (!this->isOpen)
    {
        std::cout << "Соединение №" << this->id << " уже закрыто" << std::endl;
        return;
    }
    this->isOpen = false;
    std::cout << "Соединение №" << this->id << " закрыто" << std::endl;
}

bool OnlyOneConnection::getIsOpen() const
{
    return this->isOpen;
}

bool OnlyOneConnection::getIsAlive() const
{
    return this->isAlive;
}

void OnlyOneConnection::kill()
{
    if (!this->isAlive)
    {
        std::cout << "Соединение №" << this->id << " уже мертво" << std::endl;
        return;
    }
    this->isAlive = false;
    this->isOpen = false;
    std::cout << "Соединение №" << this->id << " УПАЛО!" << std::endl;
}

int OnlyOneConnection::getId() const
{
    return this->id;
}

void OnlyOneConnection::reopen()
{
    if (this->isAlive && this->isOpen)
    {
        std::cout << "Соединение №" << this->id << " уже открыто" << std::endl;
        return;
    }
    this->isAlive = true;
    this->isOpen = true;
    std::cout << "Соединение №" << this->id << " переоткрыто" << std::endl;
}