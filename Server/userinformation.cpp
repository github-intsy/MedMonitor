#include "userinformation.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlTableModel>
#include <QMessageBox>
#include <QStringList>
#include <QHeaderView>
UserInformation::UserInformation(QWidget *parent)
    : QWidget{parent}
    ,_table{nullptr}
    ,_usernameEdit{nullptr}
    ,_passwdEdit{nullptr}
{
    initLayout();
}

void UserInformation::initLayout()
{
    QHBoxLayout* firstRow = new QHBoxLayout;
    QHBoxLayout* secondRow = new QHBoxLayout;
    QVBoxLayout* gLayout = new QVBoxLayout(this);

    QLabel* username = new QLabel("Username:");
    _usernameEdit = new QLineEdit;
    QLabel* passwd = new QLabel("Password:");
    _passwdEdit = new QLineEdit;

    QPushButton* search = new QPushButton("Search");
    QPushButton* searchAll = new QPushButton("Search ALL");
    QPushButton* add = new QPushButton("Add");
    QPushButton* del = new QPushButton("Delete");

    _table = new QTableWidget;
    _table->setColumnCount(3);
    QStringList headers = {"User Id", "Username", "Password"};
    _table->setHorizontalHeaderLabels(headers);
    _table->resizeColumnsToContents();
    _table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    _table->verticalHeader()->setVisible(false);

    //发出查找所有用户的信号
    connect(searchAll, &QPushButton::clicked, this, &UserInformation::RequestAllUsers);
    connect(add, &QPushButton::clicked, this, &UserInformation::onAddButton);
    connect(del, &QPushButton::clicked, this, &UserInformation::onDelButton);
    connect(search, &QPushButton::clicked, this, &UserInformation::onSearchButton);

    firstRow->addWidget(username);
    firstRow->addWidget(_usernameEdit);
    firstRow->addWidget(passwd);
    firstRow->addWidget(_passwdEdit);

    secondRow->addWidget(search);
    secondRow->addWidget(searchAll);
    secondRow->addWidget(add);
    secondRow->addWidget(del);

    gLayout->addLayout(firstRow);
    gLayout->addLayout(secondRow);
    gLayout->addWidget(_table);
}

void UserInformation::onAllUsersResult(const QList<UserInfor> &users)
{
    //设置行数
    _table->setRowCount(users.size());
    //填充数据
    for(int i = 0; i < users.size(); ++i)
    {
        const UserInfor& info = users[i];
        QTableWidgetItem* idItem = new QTableWidgetItem(QString::number(info.userId));
        QTableWidgetItem* nameItem = new QTableWidgetItem(info.username);
        QTableWidgetItem* password = new QTableWidgetItem(info.password);

        idItem->setFlags(idItem->flags() & ~Qt::ItemIsEnabled);
        nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEnabled);
        password->setFlags(password->flags() & ~Qt::ItemIsEnabled);

        _table->setItem(i, 0, idItem);
        _table->setItem(i, 1, nameItem);
        _table->setItem(i, 2, password);
    }
}

void UserInformation::onAddButton()
{
    if(_usernameEdit->text().isEmpty() || _passwdEdit->text().isEmpty())
    {
        QMessageBox::warning(this->parentWidget(), "warning", "User name and password show not empty");
        return;
    }
    emit addUser(_usernameEdit->text(), _passwdEdit->text());
}

void UserInformation::onDelButton()
{
    if(_usernameEdit->text().isEmpty() || _passwdEdit->text().isEmpty())
    {
        QMessageBox::warning(this->parentWidget(), "warning", "User name and password show not empty");
        return;
    }
    emit delUser(_usernameEdit->text(), _passwdEdit->text());
}

void UserInformation::onSearchButton()
{
    if(_usernameEdit->text().isEmpty() || _passwdEdit->text().isEmpty())
    {
        QMessageBox::warning(this->parentWidget(), "warning", "User name and password show not empty");
        return;
    }
    emit searchUser(_usernameEdit->text(), _passwdEdit->text());
}
