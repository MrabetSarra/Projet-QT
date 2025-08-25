#include "connection.h"
#include <QDebug>

connection::connection()
{
}

bool connection::createconnect()
{
    bool test = false;
    QSqlDatabase db = QSqlDatabase::addDatabase("QODBC");
    db.setDatabaseName("test-bd");
    db.setUserName("jizel");
    db.setPassword("sys");

    if (db.open())
    {
        test = true;
    }
    else
    {
        qDebug() << "Error: " << db.lastError().text();
    }

    return test;
}
