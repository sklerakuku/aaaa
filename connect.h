#ifndef CONNECT_H
#define CONNECT_H

#include <QtWidgets>
#include <QtSql>
#include <QTextCodec>

namespace db
{
    bool connect();
}

bool db::connect()
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QMYSQL");

    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));

    db.setHostName("localhost");
    db.setPort(3306);

    db.setUserName("root"); // имя пользователя
    db.setPassword("root"); // пароль

    db.setDatabaseName("prod");

    if (!db.open()) {
        qDebug() << "Database error:" << db.lastError().text();
        return false;
    }

    // Создание таблицы users с полем is_blocked, если её нет
    QSqlQuery query;
    query.exec("CREATE TABLE IF NOT EXISTS users ("
               "id INT PRIMARY KEY AUTO_INCREMENT, "
               "login VARCHAR(50) UNIQUE NOT NULL, "
               "password VARCHAR(32) NOT NULL, "
               "is_blocked TINYINT DEFAULT 0)");

    // Добавление тестового пользователя (если нет)
    query.exec("INSERT IGNORE INTO users (login, password) VALUES ('admin', '202cb962ac59075b964b07152d234b70')");

    return true;
}

#endif // CONNECT_H
