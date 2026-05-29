#include "widget.h"
#include "userinformation.h"
#include "waveformdisplay.h"
#include "tcpworker.h"
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QTabWidget>
#include <QLabel>
#include <QFile>
#include <QSqlError>
#include <QSqlQuery>
#include <QMessageBox>
#include <QApplication>
#include <QThread>
#include <QStyle>
Widget::Widget(QWidget *parent)
    : QWidget(parent)
    ,_userTab(nullptr)
    ,_waveTab(nullptr)
    ,_tcpThread(nullptr)
    ,_sqlThread(nullptr)
    ,_tcpWorker(nullptr)
    ,_sqlWorker(nullptr)
{
    /* 不给父对象
    addTab会自动将tabWIdget设置为父对象 */
    _userTab = new UserInformation;
    _waveTab = new WaveformDisplay;
    createTcpWorkThread();
    createSqlWorkThread();
    connectTcpAndSql();
    initWidgetLayout();
    QFile file(":/resource/mainWidget.qss");
    if(file.open(QIODevice::ReadOnly))
        this->setStyleSheet(file.readAll());
    else
        QMessageBox::warning(this, "警告", "样式读取错误，请检查文件是否存在！");
}

Widget::~Widget()
{
    if(_tcpThread)
    {
        _tcpThread->quit();
        _tcpThread->wait();
    }
    if(_sqlThread)
    {
        _sqlThread->quit();
        _sqlThread->wait();
    }
}


void Widget::initWidgetLayout()
{
    this->resize(760, 880);
    QPushButton* open = new QPushButton("open");
    QPushButton* close = new QPushButton("close");
    QLabel* status = new QLabel;
    QHBoxLayout* firstLayout = new QHBoxLayout;
    QVBoxLayout* gLayout = new QVBoxLayout(this);
    QTabWidget* tab = new QTabWidget;
    tab->addTab(_userTab,"User information");
    tab->addTab(_waveTab, "Waveform display");

    status->setObjectName("statusLabel");
    connect(open, &QPushButton::clicked, this, [=](){
        emit openButtonClicked();
    });
    connect(close, &QPushButton::clicked, this, [=](){
        emit closeButtonClicked();
    });

    //调用sql查询所有用户信息
    //userTab->sql
    connect(_userTab, &UserInformation::RequestAllUsers, _sqlWorker, &sqlWorker::onRequestAllUsers);
    connect(_userTab, &UserInformation::addUser, _sqlWorker, &sqlWorker::onAddUser);
    connect(_userTab, &UserInformation::delUser, _sqlWorker, &sqlWorker::onDelUser);
    connect(_userTab, &UserInformation::searchUser, _sqlWorker, &sqlWorker::onSearchUser);
    //sql->userTab
    connect(_sqlWorker, &sqlWorker::allUsersResult, _userTab, &UserInformation::onAllUsersResult);

    //waveTab->sql
    connect(_waveTab, &WaveformDisplay::requestHealthData, _sqlWorker, &sqlWorker::onRequestHealthData);
    //sql->waveTab
    connect(_sqlWorker, &sqlWorker::healthDataResult, _waveTab, &WaveformDisplay::onhealthDataResult);
    firstLayout->addWidget(open);
    firstLayout->addWidget(close);
    firstLayout->addWidget(status);
    gLayout->addLayout(firstLayout);
    gLayout->addWidget(tab);

}

void Widget::createTcpWorkThread()
{
    _tcpThread = new QThread(this);
    _tcpWorker = new tcpWorker;
    _tcpWorker->moveToThread(_tcpThread);
    //线程结束删除worker
    connect(_tcpThread, &QThread::finished, _tcpWorker, &QObject::deleteLater);
    connect(_tcpWorker, &tcpWorker::sendOpenSuccess, this, &Widget::onOpenSuccess);
    connect(_tcpWorker, &tcpWorker::closeServerSuccess, this, &Widget::onCloseSuccess);
    //ui信号->线程槽
    connect(this, &Widget::openButtonClicked, _tcpWorker, &tcpWorker::onOpenButtonClicked);
    connect(this, &Widget::closeButtonClicked, _tcpWorker, &tcpWorker::onCloseButtonClicked);
    _tcpThread->start();
}

void Widget::createSqlWorkThread()
{
    _sqlThread = new QThread(this);
    _sqlWorker = new sqlWorker;
    _sqlWorker->moveToThread(_sqlThread);
    connect(_sqlThread, &QThread::finished, _sqlWorker, &QObject::deleteLater);
    //ui->sql

    //sql->ui
    connect(_sqlWorker, &sqlWorker::sendMessageBox, this, &Widget::onMessageBox);
    _sqlThread->start();
}

void Widget::connectTcpAndSql()
{
    //tcp->sql
    connect(_tcpWorker, &tcpWorker::requestLogin, _sqlWorker, &sqlWorker::onRequestLogin);
    connect(_tcpWorker, &tcpWorker::requestRegister, _sqlWorker, &sqlWorker::onRequestRegister);
    connect(_tcpWorker, &tcpWorker::requestUpdate, _sqlWorker, &sqlWorker::onRequestUpdata);
    //tcp<-sql
    connect(_sqlWorker, &sqlWorker::sendTcpResponse, _tcpWorker, &tcpWorker::onSendTcpResponse);
    connect(_sqlWorker, &sqlWorker::sendTcpLoginSuccess, _tcpWorker, &tcpWorker::onSendTcpLoginSuccess);
    connect(_sqlWorker, &sqlWorker::sendTcpRegisterSuccess, _tcpWorker, &tcpWorker::onSendTcpRegisterSuccess);
}

void Widget::onMessageBox(sqlWorker::FLAG flag, const QString &message)
{
    QMessageBox msgBox(this);
    QString msgUnknow="Unknow flag message";
    bool status = false;
    if(flag == sqlWorker::FLAG::ERROR)
    {
        msgBox.setWindowTitle("Error");
        msgBox.setIcon(QMessageBox::Critical);
        status = true;
    }
    else if(flag == sqlWorker::FLAG::WARNING)
    {
        msgBox.setWindowTitle("Warning");
        msgBox.setIcon(QMessageBox::Warning);
    }
    else if(flag == sqlWorker::FLAG::SUCCESS)
    {
        msgBox.setWindowTitle("Information");
        msgBox.setIcon(QMessageBox::Information);
    }
    else
    {
        msgBox.setWindowTitle("Warning");
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.setText(msgUnknow);
        msgBox.exec();
        return;
    }

    msgBox.setText(message);
    msgBox.resize(QSize(240, 120));
    msgBox.exec();
    if(status)
        QApplication::quit();
    return;
}

void Widget::onOpenSuccess()
{
    QLabel* statusLabel = nullptr;
    statusLabel = this->findChild<QLabel*>("statusLabel");
    if(statusLabel)
    {
        statusLabel->setProperty("status", "connect");
        statusLabel->style()->unpolish(statusLabel);
        statusLabel->style()->polish(statusLabel);
    }
}

void Widget::onCloseSuccess()
{
    QLabel* statusLabel = nullptr;
    statusLabel = this->findChild<QLabel*>("statusLabel");
    if(statusLabel)
    {
        statusLabel->setProperty("status", "disconnect");
        statusLabel->style()->unpolish(statusLabel);
        statusLabel->style()->polish(statusLabel);
    }
}


/*
 * close按钮                                1       √
 * 服务端qlabel在线状态的颜色变更             2       √
 * 客户端收到服务端的消息处理                 3       √
 * 客户端时钟事件发送数据                     4       √
 * 服务端接收存储数据                                √
 * QtableWidget模块中的Waveformdisplay窗口实现
 * query data按钮                           5
 * waveformdisplay按钮                      6
 * 左侧数据库列表实现，读取到数据发送两个信号   7
 *  1. 更新左侧列表
 *  2. 更新右侧两个图
 *  3. 上面一行的时间间隔
 *
 */











