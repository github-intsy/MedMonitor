#include "sqlworker.h"
#include <QSqlQuery>
#include <QJsonObject>
#include <QJsonValue>
#include <QSqlError>
sqlWorker::sqlWorker(QObject *parent)
    : QObject{parent}
{
    initSqlDatabase();
}

void sqlWorker::onRequestLogin(QTcpSocket *clnt_socket, const QString &username, const QString &password)
{
    QSqlQuery query(_database);
    query.prepare(R"(SELECT user_id, username, password FROM users WHERE username = ?)");
    query.addBindValue(username);
    //
    if(!query.exec())
    {
        emit sendMessageBox(FLAG::ERROR, "Query failed:" +query.lastError().text());
        emit sendTcpResponse(clnt_socket, CMD_FLAG::ON_LOGIN, CMD_FLAG::DATABASE_ERROR, "Database error");
        return;
    }
    //查询用户是否存在
    if(!query.next())
    {
        emit sendTcpResponse(clnt_socket, CMD_FLAG::ON_LOGIN, CMD_FLAG::USER_NOT_EXISTS, "User dose not exist");
        return;
    }
    //验证密码
    QString dbPassword = query.value("password").toString();
    if(dbPassword != password)
    {
        emit sendTcpResponse(clnt_socket, CMD_FLAG::ON_LOGIN, CMD_FLAG::PASSWD_ERROR, "Password error");
        return;
    }
    //登录成功
    int userId = query.value("user_id").toInt();
    emit sendTcpLoginSuccess(clnt_socket, userId);
}

void sqlWorker::onRequestRegister(QTcpSocket *clnt_socket, const QString &username, const QString &password)
{
    QSqlQuery checkQuery(_database);
    checkQuery.prepare(R"(SELECT user_id FROM users WHERE username = ?)");
    checkQuery.addBindValue(username);
    //查询用户
    if(!checkQuery.exec())
    {
        emit sendTcpResponse(clnt_socket, CMD_FLAG::ON_REGIST, CMD_FLAG::DATABASE_ERROR, "Database error during username check");
        return;
    }
    if(checkQuery.next())
    {
        emit sendTcpResponse(clnt_socket, CMD_FLAG::ON_REGIST,CMD_FLAG::USER_EXISTS, "Username already exists");
        return;
    }
    //插入用户
    QSqlQuery insertQuery(_database);
    insertQuery.prepare(R"(INSERT INTO users (username, password) VALUES (?, ?))");
    insertQuery.addBindValue(username);
    insertQuery.addBindValue(password);
    if(!insertQuery.exec())
    {
        emit sendTcpResponse(clnt_socket, CMD_FLAG::ON_REGIST, CMD_FLAG::DATABASE_ERROR, "Failed to create user");
        return;
    }
    int newUserId = insertQuery.lastInsertId().toInt();
    emit sendTcpRegisterSuccess(clnt_socket, newUserId);
}

void sqlWorker::onRequestUpdata(const QJsonArray &dataArray, const int userId)
{
    QSqlQuery query(_database);
    //开启事务
    _database.transaction();

    int successCount = 0;
    for(const QJsonValue& val : dataArray)
    {
        QJsonObject item = val.toObject();
        qint64 timestamp = item["time"].toInteger();
        double temp = item["temp"].toDouble();
        double oxygen = item["oxygen"].toDouble();
        bool tempAbnormal = item["tempAbnormal"].toBool();
        bool oxyAbnormal = item["oxyAbnormal"].toBool();
        query.prepare(R"(INSERT INTO health_data
        (user_id, timestamp, temperature, oxygen, temp_abnormal, oxy_abnormal)
        VALUES (?, ?, ?, ?, ?, ?))");
        query.addBindValue(userId);
        query.addBindValue(timestamp);
        query.addBindValue(temp);
        query.addBindValue(oxygen);
        query.addBindValue(tempAbnormal);
        query.addBindValue(oxyAbnormal);
        if(query.exec()) ++successCount;
    }
    if(!_database.commit())
    {
        _database.rollback();
        qWarning() << QString(R"(User id: %1, upload failed)").arg(userId);
    }
    else
    {
        qInfo() << QString(R"(User id: %1, uploaded %2 records)").arg(userId).arg(successCount);
    }
}

void sqlWorker::onRequestAllUsers()
{
    QList<UserInfor> users;
    QSqlQuery query(_database);
    query.prepare(R"(SELECT * FROM users ORDER BY user_id)");

    if(!query.exec())
    {
        emit sendMessageBox(FLAG::ERROR, "Query all users failed: " + query.lastError().text());
        return;
    }
    while(query.next())
    {
        UserInfor info;
        info.userId = query.value("user_id").toInt();
        info.username = query.value("username").toString();
        info.password = query.value("password").toString();
        users.append(info);
    }
    emit allUsersResult(users);
}

void sqlWorker::onRequestHealthData(const QString &username, qint64 startTime, qint64 endTime)
{
    QSqlQuery query(_database);
    query.prepare(R"(SELECT user_id FROM users WHERE username = ?)");
    query.addBindValue(username);
    if(!query.exec())
    {
        emit sendMessageBox(FLAG::ERROR, "Database error during username check");
        return;
    }
    //需要用户存在
    if(!query.next())
    {
        emit sendMessageBox(FLAG::WARNING, "User dose not exist");
        return;
    }
    int userId = query.value("user_id").toInt();
    QSqlQuery queryHealth(_database);
    queryHealth.prepare(R"(SELECT * FROM health_data WHERE user_id = ? AND timestamp BETWEEN ? AND ? ORDER BY timestamp ASC)");
    queryHealth.addBindValue(userId);
    queryHealth.addBindValue(startTime);
    queryHealth.addBindValue(endTime);
    if(!queryHealth.exec())
    {
        emit sendMessageBox(FLAG::ERROR, "Database error during username check");
        return;
    }
    // qDebug() << "health data exits";
    QList<HealthData> dataList;
    while (queryHealth.next()) {
        HealthData data;
        data.id = queryHealth.value("id").toInt();
        data.userId = queryHealth.value("user_id").toInt();
        data.timestamp = queryHealth.value("timestamp").toLongLong();  // 毫秒
        data.temperature = queryHealth.value("temperature").toDouble();
        data.oxygen = queryHealth.value("oxygen").toDouble();
        data.tempAbnormal = queryHealth.value("temp_abnormal").toBool();
        data.oxyAbnormal = queryHealth.value("oxy_abnormal").toBool();
        dataList.append(data);
        // qDebug() << data.id << data.userId << data.timestamp << data.oxygen << data.oxyAbnormal << data.temperature << data.tempAbnormal;
    }
    emit healthDataResult(dataList, username);
}

void sqlWorker::onAddUser(const QString &username, const QString &password)
{
    QSqlQuery query(_database);
    query.prepare(R"(SELECT user_id FROM users WHERE username = ?)");
    query.addBindValue(username);
    if(!query.exec())
    {
        emit sendMessageBox(FLAG::ERROR, "Database error during username check");
        return;
    }
    if(query.next())
    {
        emit sendMessageBox(FLAG::WARNING, "Username already exits");
        return;
    }
    //插入用户
    QSqlQuery insertQuery(_database);
    insertQuery.prepare(R"(INSERT INTO users (username, password) VALUES (?, ?))");
    insertQuery.addBindValue(username);
    insertQuery.addBindValue(password);
    if(!insertQuery.exec())
    {
        emit sendMessageBox(FLAG::ERROR, "Failed to create user");
        return;
    }
    onRequestAllUsers();//同步用户列表
}

void sqlWorker::onDelUser(const QString &username, const QString &password)
{
    QSqlQuery query(_database);
    query.prepare(R"(SELECT user_id, password FROM users WHERE username = ?)");
    query.addBindValue(username);
    if(!query.exec())
    {
        emit sendMessageBox(FLAG::ERROR, "Database error during username check");
        return;
    }
    //需要用户存在
    if(!query.next())
    {
        emit sendMessageBox(FLAG::WARNING, "User dose not exist");
        return;
    }
    //检验用户密码是否正确
    QString dbPassword = query.value("password").toString();
    if(dbPassword != password)
    {
        emit sendMessageBox(FLAG::WARNING, "Password error");
        return;
    }
    //获取到账号id后执行删除操作
    int userId = query.value("user_id").toInt();
    QSqlQuery delQuery(_database);
    delQuery.prepare(R"(DELETE FROM users WHERE user_id = ?)");
    delQuery.addBindValue(userId);
    if(!delQuery.exec())
    {
        emit sendMessageBox(FLAG::ERROR, "Database error during username check");
        return;
    }
    emit sendMessageBox(FLAG::SUCCESS, QString("Delete %1 success").arg(username));
    onRequestAllUsers();//同步数据
}

void sqlWorker::onSearchUser(const QString &username, const QString &password)
{
    QList<UserInfor> users;
    QSqlQuery query(_database);
    query.prepare(R"(SELECT * FROM users WHERE username = ?)");
    query.addBindValue(username);
    if(!query.exec())
    {
        emit sendMessageBox(FLAG::ERROR, "Database error during username check");
        return;
    }
    //需要用户存在
    if(!query.next())
    {
        emit sendMessageBox(FLAG::WARNING, "User dose not exist");
        return;
    }
    //检验用户密码是否正确
    QString dbPassword = query.value("password").toString();
    if(dbPassword != password)
    {
        emit sendMessageBox(FLAG::WARNING, "Password error");
        return;
    }
    //账号密码正确，账号存在
    UserInfor info;
    info.userId = query.value("user_id").toInt();
    info.username = query.value("username").toString();
    info.password = query.value("password").toString();
    users.append(info);
    //只添加一个用户，复用逻辑
    emit allUsersResult(users);
}

void sqlWorker::initSqlDatabase()
{
    _database = QSqlDatabase::addDatabase("QSQLITE");//添加数据库驱动
    _database.setDatabaseName("VitalDB.db");//设置数据库名称
    if(_database.open())
    {
        QSqlQuery query(_database);
        QString createUsers = R"(
            CREATE TABLE IF NOT EXISTS "users" (
                "user_id" INTEGER PRIMARY KEY AUTOINCREMENT,
                "username" TEXT UNIQUE NOT NULL,
                "password" TEXT NOT NULL
            );
        )";
        QString createHealthData = R"(
            CREATE TABLE IF NOT EXISTS "health_data"(
                "id" INTEGER PRIMARY KEY AUTOINCREMENT,
                "user_id" INTEGER NOT NULL,
                "timestamp" INTEGER NOT NULL,
                "temperature" REAL,
                "oxygen" REAL,
                "temp_abnormal" INTEGER DEFAULT 0,
                "oxy_abnormal" INTEGER DEFAULT 0,
                FOREIGN KEY("user_id") REFERENCES "users" ON DELETE CASCADE
            );
        )";
        QString idx = R"(CREATE INDEX IF NOT EXISTS "idx_health_user_time" ON "health_data"("user_id", "timestamp");)";
        if(!_database.transaction())//开始事务
        {
            emit sendMessageBox(FLAG::ERROR, "Failed to start transcation: " + _database.lastError().text());
            _database.close();
            return;
        }
        if(!query.exec(createUsers))
        {
            emit sendMessageBox(FLAG::ERROR, "Failed to create users table: " + _database.lastError().text());
            _database.rollback();
            _database.close();
            return;
        }
        if(!query.exec(createHealthData))
        {
            emit sendMessageBox(FLAG::ERROR, "Failed to create health table: " + _database.lastError().text());
            _database.rollback();
            _database.close();
            return;
        }
        if(!query.exec(idx))
        {
            emit sendMessageBox(FLAG::ERROR, "Failed to create idx: " + _database.lastError().text());
            _database.rollback();
            _database.close();
            return;
        }
        if(!_database.commit())
        {
            emit sendMessageBox(FLAG::ERROR, "Failed to commit transaction: " + _database.lastError().text());
            _database.rollback();
            _database.close();
            return;
        }
        qDebug() << "Database init success";
    }
    else
    {
        emit sendMessageBox(FLAG::ERROR,  "Database open error: " + _database.lastError().text());
        return;
    }
}
