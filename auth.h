#ifndef AUTH_H
#define AUTH_H

#include <QtWidgets>
#include <QtSql>
#include <random>

namespace Ui {
class Auth;
}

class Auth : public QWidget
{
    Q_OBJECT

public:
    explicit Auth(QWidget *parent = 0);
    ~Auth();

private slots:
    void on_enterButton_clicked();

private:
    Ui::Auth *ui;

    // Счетчик неудачных попыток
    QMap<QString, int> failedAttempts;
    QMap<QString, bool> blockedUsers;

    // Методы для работы с блокировкой
    bool isUserBlocked(const QString& login);
    void blockUser(const QString& login);
    void incrementFailedAttempts(const QString& login);
    void resetFailedAttempts(const QString& login);

    // Методы для работы с пазлом
    void setupPuzzleTable();      // Настройка таблицы пазла
    void shufflePuzzle();          // Перемешивание фрагментов
    bool isPuzzleCorrect();        // Проверка правильности сборки
    void resetPuzzle();            // Сброс пазла
};

#endif // AUTH_H
