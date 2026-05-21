#include "auth.h"
#include "connect.h"
#include "ui_auth.h"
#include "mytablewidget.h"
#include <random>
#include <QDebug>

Auth::Auth(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Auth)
{
    ui->setupUi(this);

    if (!db::connect())
    {
        QMessageBox::critical(0, "Ошибка", "Ошибка подключения к БД!");
    }
    else
    {
        qDebug() << "Соединение успешно!";
    }

    setupPuzzleTable();
}

Auth::~Auth()
{
    delete ui;
}

void Auth::setupPuzzleTable()
{
    // Настройка размеров таблицы
    ui->tableWidget->setRowCount(2);
    ui->tableWidget->setColumnCount(2);
    ui->tableWidget->horizontalHeader()->setVisible(false);
    ui->tableWidget->verticalHeader()->setVisible(false);
    ui->tableWidget->setIconSize(QSize(100, 100));

    // Установка размера ячеек
    for (int col = 0; col < 2; ++col) {
        ui->tableWidget->setColumnWidth(col, 100);
    }
    for (int row = 0; row < 2; ++row) {
        ui->tableWidget->setRowHeight(row, 100);
    }

    // Загрузка пазла в случайном порядке
    shufflePuzzle();
}

void Auth::shufflePuzzle()
{
    // Исходный порядок фрагментов
    std::vector<int> numbers = {1, 2, 3, 4};

    // Перемешивание
    unsigned seed = std::chrono::system_clock::now().time_since_epoch().count();
    std::shuffle(numbers.begin(), numbers.end(), std::default_random_engine(seed));

    qDebug() << "Порядок фрагментов:" << numbers.data();

    int index = 0;
    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < 2; ++col) {
            QTableWidgetItem *item = new QTableWidgetItem();
            int num = numbers[index];

            // Загрузка изображения из ресурсов
            QString iconPath = QString(":/puzzle/%1.png").arg(num);
            QIcon icon(iconPath);

            if (icon.isNull()) {
                // Если изображение не найдено, создаем заглушку
                QPixmap pixmap(80, 80);
                pixmap.fill(QColor(100 + num * 50, 100 + num * 30, 200));
                item->setIcon(QIcon(pixmap));
                qDebug() << "Изображение не найдено:" << iconPath;
            } else {
                item->setIcon(icon);
            }

            item->setText(QString::number(num));
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable |
                          Qt::ItemIsDragEnabled | Qt::ItemIsDropEnabled);

            ui->tableWidget->setItem(row, col, item);
            index++;
        }
    }
}

bool Auth::isPuzzleCorrect()
{
    std::vector<int> originalOrder = {1, 2, 3, 4};
    std::vector<int> currentOrder;

    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < 2; ++col) {
            QTableWidgetItem *item = ui->tableWidget->item(row, col);
            if (!item) {
                return false;
            }
            int num = item->text().toInt();
            currentOrder.push_back(num);
        }
    }

    qDebug() << "Текущий порядок:" << currentOrder.data();
    qDebug() << "Правильный порядок:" << originalOrder.data();

    return currentOrder == originalOrder;
}

void Auth::resetPuzzle()
{
    shufflePuzzle();
}

bool Auth::isUserBlocked(const QString& login)
{
    // Сначала проверяем в кэше
    if (blockedUsers.contains(login) && blockedUsers[login]) {
        return true;
    }

    // Проверяем в БД
    QSqlQuery query;
    query.prepare("SELECT is_blocked FROM users WHERE login = :login");
    query.bindValue(":login", login);

    if (query.exec() && query.next()) {
        bool blocked = query.value(0).toBool();
        blockedUsers[login] = blocked;
        return blocked;
    }

    return false;
}

void Auth::blockUser(const QString& login)
{
    blockedUsers[login] = true;

    QSqlQuery query;
    query.prepare("UPDATE users SET is_blocked = 1 WHERE login = :login");
    query.bindValue(":login", login);

    if (!query.exec()) {
        qDebug() << "Ошибка блокировки пользователя:" << query.lastError().text();
    } else {
        qDebug() << "Пользователь" << login << "заблокирован";
    }
}

void Auth::incrementFailedAttempts(const QString& login)
{
    failedAttempts[login] = failedAttempts.value(login, 0) + 1;
    qDebug() << "Неудачных попыток для" << login << ":" << failedAttempts[login];

    if (failedAttempts[login] >= 3) {
        blockUser(login);
    }
}

void Auth::resetFailedAttempts(const QString& login)
{
    failedAttempts[login] = 0;

    // Сбрасываем попытки в БД
    QSqlQuery query;
    query.prepare("UPDATE users SET count_try = 0 WHERE login = :login");
    query.bindValue(":login", login);
    query.exec();
}

void Auth::on_enterButton_clicked()
{
    // Проверка заполнения полей
    if (ui->loginEdit->text().isEmpty() || ui->passEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Ошибка!",
                           "Поля 'Логин' и 'Пароль' обязательны для заполнения",
                           QMessageBox::Ok);
        return;
    }

    QString login = ui->loginEdit->text();
    QString pass = ui->passEdit->text();

    // Проверка блокировки
    if (isUserBlocked(login)) {
        QMessageBox::critical(this, "Доступ запрещен",
                            "Вы заблокированы. Обратитесь к администратору.",
                            QMessageBox::Ok);
        return;
    }

    // -------------------------------ПРОВЕРЯЕМ ПАЗЛ----------------------------------------------
    if (!isPuzzleCorrect()) {
        QMessageBox::warning(this, "Проверка капчи",
                           "Пазл собран неправильно! Переставьте фрагменты в правильном порядке (1,2,3,4 слева направо, сверху вниз).",
                           QMessageBox::Ok);

        // Увеличиваем счетчик попыток
        incrementFailedAttempts(login);

        if (failedAttempts[login] >= 3) {
            QMessageBox::critical(this, "Блокировка",
                                "Вы заблокированы. Обратитесь к администратору.",
                                QMessageBox::Ok);
        } else {
            // Перемешиваем пазл при ошибке
            resetPuzzle();
        }
        return;
    }

    // Хеширование пароля
    QByteArray ba = pass.toUtf8();
    QString pass_hash = QCryptographicHash::hash(ba, QCryptographicHash::Md5).toHex();

    // Проверка учетных данных
    QSqlQuery query;
    query.prepare("SELECT id FROM users WHERE login = :login AND password = :password");
    query.bindValue(":login", login);
    query.bindValue(":password", pass_hash);

    if (!query.exec()) {
        QMessageBox::critical(this, "Ошибка!",
                            "Ошибка выполнения запроса: " + query.lastError().text(),
                            QMessageBox::Ok);
        return;
    }

    if (query.next()) {
        // Успешная авторизация
        int userId = query.value(0).toInt();
        resetFailedAttempts(login);

        QMessageBox::information(this, "Успех!",
                               QString("%1, Вы успешно авторизовались! ID: %2").arg(login).arg(userId),
                               QMessageBox::Ok);

        // Здесь можно открыть главное окно приложения
        // MainWindow* mainWindow = new MainWindow(userId);
        // mainWindow->show();
        // this->close();

    } else {
        // Неверный логин или пароль
        incrementFailedAttempts(login);

        if (failedAttempts[login] >= 3) {
            QMessageBox::critical(this, "Блокировка",
                                "Вы заблокированы. Обратитесь к администратору.",
                                QMessageBox::Ok);
        } else {
            QMessageBox::critical(this, "Ошибка!",
                                QString("Вы ввели неверный логин или пароль.\nОсталось попыток: %1")
                                .arg(3 - failedAttempts[login]),
                                QMessageBox::Ok);
        }
    }
}
