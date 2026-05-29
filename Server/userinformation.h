#ifndef USERINFORMATION_H
#define USERINFORMATION_H

#include "cmdflag.h"
#include <QWidget>
#include <QList>

class QTableWidget;
class QLineEdit;

class UserInformation : public QWidget
{
    Q_OBJECT
public:
    explicit UserInformation(QWidget *parent = nullptr);
private:
    void initLayout();
signals:
    void RequestAllUsers();
    void addUser(const QString& username, const QString& password);
    void delUser(const QString& username, const QString& password);
    void searchUser(const QString& username, const QString& password);
public slots:
    void onAllUsersResult(const QList<UserInfor>& users);
private slots:
    void onAddButton();
    void onDelButton();
    void onSearchButton();
private:
    QTableWidget* _table;
    QLineEdit* _usernameEdit;
    QLineEdit* _passwdEdit;
};

#endif // USERINFORMATION_H
