#ifndef ONLYONECONNECTION_H
#define ONLYONECONNECTION_H

#include <string>
#include <iostream>

class OnlyOneConnection
{
private:
    int id;
    bool isOpen;
    bool isAlive;

public:
    OnlyOneConnection(int newId);
    ~OnlyOneConnection();
    void query(const std::string& sql);
    void close();
    bool getIsOpen() const;
    bool getIsAlive() const;
    void kill();
    int getId() const;
    void reopen();
};

#endif