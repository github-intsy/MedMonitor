#include "widget.h"
#include "tcpconnect.h"
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QFile>
#include <QMessageBox>
#include <QString>
#include <QKeyEvent>
#include <QDebug>
#include <QApplication>
#include <QSpacerItem>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QSize>
#include <QLineEdit>
#include <QThread>
#include <QSerialPortInfo>
#include <QStringList>
#include <QSharedPointer>

static const quint32 TIME_SPAN = 5000;//设置间隔时间

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    ,_serialPortSettings(nullptr)
    ,_userLogin(nullptr)
    ,_realTimeData(nullptr)
    ,_dataWaveForm(nullptr)
    ,_abnormalValueAlarm(nullptr)
    ,_threadSerialPort(nullptr)
    ,_workerSerialPort(nullptr)
    ,_threadTcp(nullptr)
    ,_workerTcp(nullptr)
    ,_temperatureNums(nullptr)
    ,_oxygenNums(nullptr)
    ,_tempPlot(nullptr)
    ,_oxyPlot(nullptr)
    ,_timer(nullptr)
    ,_miniTemp(36.0)
    ,_maxiTemp(37.0)
    ,_miniOxygen(95)
    ,_maxiOxygen(100)
    ,_loginFlag(false)
{
    createWorkerSerialPortThread();
    createWorkerTcpThread();
    initWidgetLayout();
    createSerialBoxGroup();
    createUserBoxGroup();
    createRealtimeBoxGroup();
    createDataBoxGroup();
    createAbnormalBoxGroup();
    loadStyleFile();
}



void Widget::initWidgetLayout()
{
    this->resize(760, 880);
    _serialPortSettings = new QGroupBox;
    _userLogin = new QGroupBox;
    _realTimeData = new QGroupBox;
    _dataWaveForm = new QGroupBox;
    _abnormalValueAlarm = new QGroupBox;

    _serialPortSettings->setTitle("Serial Port Settings");
    _userLogin->setTitle("User Login");
    _realTimeData->setTitle("Real-time data");
    _dataWaveForm->setTitle("Data waveform");
    _abnormalValueAlarm->setTitle("Abnormal value alarm");

    QHBoxLayout* firstLayout = new QHBoxLayout;
    firstLayout->addWidget(_serialPortSettings);
    firstLayout->addWidget(_userLogin);
    QHBoxLayout* secondLayout = new QHBoxLayout;
    secondLayout->addWidget(_realTimeData);
    secondLayout->addWidget(_dataWaveForm);
    secondLayout->setStretch(0, 35);
    secondLayout->setStretch(1, 65);
    QSpacerItem* verticalItem1 = new QSpacerItem(20,20);
    QSpacerItem* verticalItem2 = new QSpacerItem(20, 10);
    QVBoxLayout* globalLayout = new QVBoxLayout(this);
    globalLayout->addLayout(firstLayout, 1);
    globalLayout->addItem(verticalItem1);
    globalLayout->addLayout(secondLayout, 5);
    globalLayout->addItem(verticalItem2);
    globalLayout->addWidget(_abnormalValueAlarm, 1);
}

void Widget::createSerialBoxGroup()
{
    _timer = new QTimer(this);//创建一个定时器

    QHBoxLayout* firstLayout = new QHBoxLayout;
    QHBoxLayout* secondLayout = new QHBoxLayout;
    QVBoxLayout* groupLayout = new QVBoxLayout;
    QLabel* nameLabel = new QLabel;
    QComboBox* nameBox = new QComboBox;
    QLabel* rateLabel = new QLabel;
    QComboBox* rateBox = new QComboBox;
    QLabel* status = new QLabel;
    QPushButton* openBtn = new QPushButton;
    QPushButton* closeBtn = new QPushButton;

    groupLayout->setParent(_serialPortSettings);
    _serialPortSettings->setLayout(groupLayout);
    status->setObjectName("serialStatus");//设置对象名
    nameLabel->setText("Serial Port Name:");
    rateLabel->setText("Baud Rate:");
    openBtn->setText("Open");
    closeBtn->setText("Close");
    groupLayout->setContentsMargins(10,10,10,10);//布局内边间距
    groupLayout->setSpacing(0);//控件间间距

    //间隔指定时间后触发定时器
    connect(_timer, &QTimer::timeout, this, &Widget::onTimeout);
    //连接串口
    connect(openBtn, &QPushButton::clicked, [=](){
        const QString portName = nameBox->currentText();
        const int rate = rateBox->currentData().toInt();
        emit connectPort(portName, rate);
        _timer->start(TIME_SPAN);//启动定时器
    });
    //断开串口
    connect(closeBtn, &QPushButton::clicked, [=](){
        emit disconnectPort();
        _timer->stop();//停止定时器
    });


    firstLayout->addWidget(nameLabel);
    firstLayout->addWidget(nameBox);
    firstLayout->addWidget(rateLabel);
    firstLayout->addWidget(rateBox);

    secondLayout->addWidget(openBtn);
    secondLayout->addWidget(closeBtn);
    secondLayout->addWidget(status);

    groupLayout->addLayout(firstLayout);
    groupLayout->addLayout(secondLayout);

    QStringList serialPortName;
    for(const auto& info : QSerialPortInfo::availablePorts())
    {
        nameBox->addItem(info.portName());
    }
    rateBox->addItem("9600",9600);
    rateBox->addItem("14400", 14400);
    rateBox->addItem("19200", 19200);
    rateBox->addItem("38400", 38400);
}

void Widget::createUserBoxGroup()
{
    QHBoxLayout* firstLayout = new QHBoxLayout;
    QHBoxLayout* secondLayout = new QHBoxLayout;
    QVBoxLayout* groupLayout = new QVBoxLayout;
    QLabel* nameLabel = new QLabel;
    QLineEdit* nameEdit = new QLineEdit;
    QLabel* passwordLabel = new QLabel;
    QLineEdit* passwordEdit = new QLineEdit;
    QLabel* status = new QLabel;
    QPushButton* registerBtn = new QPushButton;
    QPushButton* loginBtn = new QPushButton;
    QPushButton* logoutBtn = new QPushButton;

    groupLayout->setParent(_userLogin);
    _userLogin->setLayout(groupLayout);
    status->setObjectName("loginStatus");
    nameLabel->setText("Username:");
    passwordLabel->setText("Password:");
    registerBtn->setText("Register");
    loginBtn->setText("Log in");
    logoutBtn->setText("Log out");
    groupLayout->setContentsMargins(10,15,10,15);
    groupLayout->setSpacing(10);
    passwordEdit->setEchoMode(QLineEdit::Password);

    connect(loginBtn, &QPushButton::clicked, this, [=](){
        sendCommand(nameEdit, passwordEdit, CMD_FLAG::LOGIN, "Please enter your account and password.");
    });
    connect(registerBtn, &QPushButton::clicked,this, [=](){
        sendCommand(nameEdit, passwordEdit, CMD_FLAG::REGIST, "Please enter your account and password.");
    });
    connect(logoutBtn, &QPushButton::clicked, this, [=](){
        //退出前将数据全部交给服务器
        onTimeout();
        sendCommand(nameEdit, passwordEdit, CMD_FLAG::LOGOUT);
    });

    firstLayout->addWidget(nameLabel);
    firstLayout->addWidget(nameEdit);
    firstLayout->addWidget(passwordLabel);
    firstLayout->addWidget(passwordEdit);

    secondLayout->addWidget(registerBtn);
    secondLayout->addWidget(loginBtn);
    secondLayout->addWidget(logoutBtn);
    secondLayout->addWidget(status);

    groupLayout->addLayout(firstLayout);
    groupLayout->addLayout(secondLayout);
}

void Widget::createRealtimeBoxGroup()
{
    QVBoxLayout* layout = new QVBoxLayout;
    QHBoxLayout* globalLayou = new QHBoxLayout(_realTimeData);
    _temperatureNums = new QLabel;
    QLabel* temperatureTitle = new QLabel("Real-time temperature/℃");
    _oxygenNums = new QLabel;
    QLabel* oxygenTitle = new QLabel("Real-time blood oxygen/%");
    QSpacerItem* item = new QSpacerItem(20,10);
    layout->addSpacerItem(item);
    layout->addWidget(_temperatureNums, 45);
    layout->addWidget(temperatureTitle,5);
    layout->addWidget(_oxygenNums, 45);
    layout->addWidget(oxygenTitle,5);
    _temperatureNums->setAlignment(Qt::AlignCenter);
    _temperatureNums->setObjectName("temperatureNum");
    _oxygenNums->setAlignment(Qt::AlignCenter);
    _oxygenNums->setObjectName("oxygenNum");

    globalLayou->addStretch(1);
    globalLayou->addLayout(layout);
    globalLayou->addStretch(1);
}

void Widget::createDataBoxGroup()
{
    _tempPlot = new QCustomPlot;
    _oxyPlot = new QCustomPlot;
    QCPGraph* tempGraph = _tempPlot->addGraph();
    QCPGraph* oxyGraph = _oxyPlot->addGraph();
    QCPGraph* tempAbnormal = _tempPlot->addGraph();
    QCPGraph* oxyAbnormal = _oxyPlot->addGraph();
    QVBoxLayout* layout = new QVBoxLayout(_dataWaveForm);
    QSpacerItem* item = new QSpacerItem(20,10);

    QSharedPointer<QCPAxisTickerDateTime> dateTicker(new QCPAxisTickerDateTime);
    double currentTime = QDateTime::currentDateTime().toSecsSinceEpoch();
    double startTime = currentTime;
    double endTime = currentTime+30;
    dateTicker->setDateTimeFormat("hh:mm:ss");
    tempGraph->setPen(QPen(Qt::blue,1));//绘制图像的颜色和线宽
    tempGraph->setScatterStyle(QCPScatterStyle::ssDisc);//设置点样式
    oxyGraph->setPen(QPen(Qt::blue,1));
    oxyGraph->setScatterStyle(QCPScatterStyle::ssDisc);//设置点样式

    tempAbnormal->setLineStyle(QCPGraph::lsNone);//不画线
    tempAbnormal->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssDisc));
    tempAbnormal->setPen(QPen(Qt::red,2));
    oxyAbnormal->setLineStyle(QCPGraph::lsNone);//不画线
    oxyAbnormal->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssDisc));
    oxyAbnormal->setPen(QPen(Qt::red,2));
    _tempPlot->xAxis->setLabel("Time");
    _tempPlot->yAxis->setLabel("Temperature/℃");
    _tempPlot->xAxis->setTicker(dateTicker);
    _tempPlot->yAxis->setRange(0,100);
    _tempPlot->xAxis->setRange(startTime, endTime);

    _oxyPlot->xAxis->setLabel("Time");
    _oxyPlot->yAxis->setLabel("blood oxygen/%");
    _oxyPlot->xAxis->setTicker(dateTicker);
    _oxyPlot->yAxis->setRange(0,100);
    _oxyPlot->xAxis->setRange(startTime, endTime);
    //开启图表交互功能
    _tempPlot->setInteractions(QCP::iRangeDrag | //拖拽平移
                              QCP::iRangeZoom | //缩放
                              QCP::iSelectAxes |   //运行选择坐标
                              QCP::iSelectPlottables);//选择凸图线
    _tempPlot->axisRect()->setRangeDrag(Qt::Horizontal | Qt::Vertical);//允许水平垂直拖拽
    _tempPlot->axisRect()->setRangeZoom(Qt::Horizontal | Qt::Vertical);//允许水平垂直缩放
    _tempPlot->axisRect()->setRangeZoomFactor(0.85);//每次缩放比例

    _oxyPlot->setInteractions(QCP::iRangeDrag | //拖拽平移
                               QCP::iRangeZoom | //缩放
                               QCP::iSelectAxes |   //运行选择坐标
                               QCP::iSelectPlottables);//选择凸图线
    _oxyPlot->axisRect()->setRangeDrag(Qt::Horizontal | Qt::Vertical);//允许水平垂直拖拽
    _oxyPlot->axisRect()->setRangeZoom(Qt::Horizontal | Qt::Vertical);//允许水平垂直缩放
    _oxyPlot->axisRect()->setRangeZoomFactor(0.85);//每次缩放比例

    layout->addSpacerItem(item);
    layout->addWidget(_tempPlot);
    layout->addWidget(_oxyPlot);

    // tempPlot->legend->setVisible(true);
}

void Widget::createAbnormalBoxGroup()
{
    QHBoxLayout* layout = new QHBoxLayout(_abnormalValueAlarm);
    QLabel* temperature1 = new QLabel("Set temperature value:");
    QLineEdit* miniTemperature = new QLineEdit;
    QLabel* wave1 = new QLabel("~");
    QLineEdit* maxiTemperature = new QLineEdit;
    QLabel* temperature2 = new QLabel("℃");
    QLabel* Oxygen = new QLabel("Set blood oxygen value:");
    QLineEdit* miniOxygen = new QLineEdit;
    QLabel* wave2 = new QLabel("~");
    QLineEdit* maxiOxygen = new QLineEdit;
    QLabel* percent = new QLabel("%");
    QLabel* status = new QLabel;

    status->setObjectName("alarmStatus");
    miniTemperature->setText(QString::number(_miniTemp));
    maxiTemperature->setText(QString::number(_maxiTemp));
    miniOxygen->setText(QString::number(_miniOxygen));
    maxiOxygen->setText(QString::number(_maxiOxygen));

    layout->addWidget(temperature1);
    layout->addWidget(miniTemperature);
    layout->addWidget(wave1);
    layout->addWidget(maxiTemperature);
    layout->addWidget(temperature2);
    layout->addWidget(Oxygen);
    layout->addWidget(miniOxygen);
    layout->addWidget(wave2);
    layout->addWidget(maxiOxygen);
    layout->addWidget(percent);
    layout->addWidget(status);

    connect(miniTemperature, &QLineEdit::editingFinished, [=](){
        _miniTemp = miniTemperature->text().toDouble();
    });
    connect(maxiTemperature, &QLineEdit::editingFinished, [=](){
        _maxiTemp = maxiTemperature->text().toDouble();
    });
    connect(miniOxygen, &QLineEdit::editingFinished, [=](){
        _miniOxygen = miniOxygen->text().toDouble();
    });
    connect(maxiOxygen, &QLineEdit::editingFinished, [=](){
        _maxiOxygen = maxiOxygen->text().toDouble();
    });
}

//串口通信线程
void Widget::createWorkerSerialPortThread()
{
    _threadSerialPort = new QThread(this);
    _workerSerialPort = new SerialWorker;
    //传递主线程的信号给子线程
    connect(this, &Widget::connectPort, _workerSerialPort, &SerialWorker::onConnectPort);
    connect(this, &Widget::disconnectPort, _workerSerialPort, &SerialWorker::onDisConnectPort);
    //接收子线程给主线程的信号
    connect(_workerSerialPort, &SerialWorker::sendToMessageBox, this, &Widget::onMessageBox);
    connect(_workerSerialPort, &SerialWorker::sendLabelStatus, this, &Widget::onLabelStatus);
    connect(_workerSerialPort, &SerialWorker::dataReceived, this, &Widget::onDataReceived);
    //线程结束自动删除worker
    connect(_threadSerialPort, &QThread::finished, _workerSerialPort, &QObject::deleteLater);
    _workerSerialPort->moveToThread(_threadSerialPort);//工作内容移交给子线程
    _threadSerialPort->start();//启动线程
}

void Widget::createWorkerTcpThread()
{
    _threadTcp = new QThread(this);
    _workerTcp = new tcpConnect;
    connect(_threadTcp, &QThread::finished, _workerTcp, &QObject::deleteLater);
    connect(_workerTcp, &tcpConnect::serverOnMessage, this, &Widget::onServerMessage);
    //绑定信号与槽
    //连接服务端
    connect(this, &Widget::connectServer, _workerTcp, &tcpConnect::onConnectServer);
    connect(this, &Widget::sendJsonData, _workerTcp, &tcpConnect::onSendJsonData);
    // _threadTcp->start();
    _workerTcp->moveToThread(_threadTcp);
    _threadTcp->start();
}
void Widget::loadStyleFile()
{
    QFile file(":/resource/style.qss");
    if(file.open(QIODevice::ReadOnly))
        this->setStyleSheet(file.readAll());
    else
        QMessageBox::warning(this, "警告", "样式读取错误，请检查文件是否存在！");
}

void Widget::sendCommand(QLineEdit *id, QLineEdit *password, CMD_FLAG cmd, const QString &warningMsg)
{
    if(id->text().isEmpty() || password->text().isEmpty())
    {
        if(!warningMsg.isEmpty())
        {
            QMessageBox::warning(this, "warning", warningMsg);
            return;
        }
    }
    if(cmd == CMD_FLAG::LOGOUT && !_loginFlag)
    {
        QMessageBox::warning(this, "warning", "Please log in first");
        return;
    }
    if(cmd == CMD_FLAG::LOGIN && _loginFlag)
    {
        onMessageBox(MSG_FLAG::WARNING, "The current user has logged in.");
        return;
    }
    emit connectServer();//如果已连接就会忽略
    QJsonObject data;
    data["cmd"]=QString::number(static_cast<int>(cmd));
    data["username"]=id->text();
    data["password"]=password->text();
    emit sendJsonData(data);
}

void Widget::onMessageBox(MSG_FLAG flag, const QString &message)
{
    switch(flag)
    {
    case MSG_FLAG::ERROR:
        QMessageBox::critical(this, "Error", message);
        QApplication::quit();
        break;
    case MSG_FLAG::WARNING:
        QMessageBox::warning(this, "Warning", message);
        break;
    case MSG_FLAG::INFO:
        QMessageBox::information(this, "Information", message);
        break;
    default:
        QMessageBox::critical(this, "错误", "unkonw error");
        break;
    }
}

void Widget::onLabelStatus(const QString& labelName, bool flag)
{
    QLabel* statusLabel = nullptr;
    //通过ObjectName找到对应的Label
    statusLabel = this->findChild<QLabel*>(labelName);
    //根据不同值修改不同状态
    if(statusLabel)
    {
        //设置动态属性
        statusLabel->setProperty("status", flag ? "connect" : "disconnect");
        //强制刷新样式
        statusLabel->style()->unpolish(statusLabel);
        statusLabel->style()->polish(statusLabel);
    }
}

void Widget::onDataReceived(double oxy, double temp)
{
    //设置当前时间的数据
    qint64 timeEpoch = QDateTime::currentMSecsSinceEpoch();
    double now = timeEpoch / 1000.0;//使用毫秒级时间戳
    HealthDataPoint point;

    _temperatureNums->setNum(temp);
    _oxygenNums->setNum(oxy);
    _tempPlot->graph(0)->addData(now, temp);
    _oxyPlot->graph(0)->addData(now, oxy);
    if(temp < _miniTemp || temp > _maxiTemp)
    {
        _tempPlot->graph(1)->addData(now, temp);
        point.tempAbnormal = true;
    }
    if(oxy < _miniOxygen || oxy > _maxiOxygen)
    {
        _oxyPlot->graph(1)->addData(now,oxy);
        point.oxyAbnormal = true;
    }
    //在正常区间
    if((temp >= _miniTemp && temp <= _maxiTemp) && (oxy >= _miniOxygen && oxy <= _maxiOxygen))
    {
        //调用槽函数，设置为绿色正常
        onLabelStatus("alarmStatus", true);
    }
    else
    {
        //调用槽函数，设置红色
        QLabel* statusLabel = this->findChild<QLabel*>("alarmStatus");
        if(statusLabel)
        {
            statusLabel->setProperty("status", "error");
            statusLabel->style()->unpolish(statusLabel);
            statusLabel->style()->polish(statusLabel);
        }
    }
    //动态调整范围，实现图像自动滚动
    double viewWidth = 15;
    if(now > _tempPlot->xAxis->range().upper)
    {
        _tempPlot->xAxis->setRange(now - viewWidth, now + viewWidth);
        _oxyPlot->xAxis->setRange(now - viewWidth, now + viewWidth);
    }
    //设置完需要刷新图标
    _tempPlot->replot();
    _oxyPlot->replot();

    //将数据存储到发送缓冲区
    point.timeStamp = timeEpoch;
    point.temperature = temp;
    point.oxygen = oxy;
    _timerSendBuffer.append(point);
    //防止未知情况导致的数据无限增加
    if(_timerSendBuffer.size() > 1000)
        _timerSendBuffer.remove(0, 500);
}

/*
    cmd: on_xxx
    status: x
    message: xxxxx
*/
void Widget::onServerMessage(QJsonObject obj)
{
    CMD_FLAG cmd = static_cast<CMD_FLAG>(obj["cmd"].toString().toInt());
    CMD_FLAG flag = static_cast<CMD_FLAG>(obj["status"].toString().toInt());
    QString message = obj["message"].toString();
    switch(cmd)
    {
    case CMD_FLAG::ON_LOGIN:
    {
        if(CMD_FLAG::SUCCESS == flag)
        {
            onLabelStatus("loginStatus", true);
            _loginFlag = true;
        }
        else
        {
            onMessageBox(MSG_FLAG::WARNING, message);
        }
        break;
    }
    case CMD_FLAG::ON_LOGOUT:
    {
        if(CMD_FLAG::SUCCESS == flag)
        {
            onLabelStatus("loginStatus", false);
            _loginFlag = false;
        }
        else
        {
            onMessageBox(MSG_FLAG::WARNING, message);
        }
        break;
    }
    case CMD_FLAG::ON_REGIST:
    {
        if(CMD_FLAG::SUCCESS == flag)
            onMessageBox(MSG_FLAG::INFO, message);
        else
            onMessageBox(MSG_FLAG::WARNING, message);
        break;
    }
    default:
        onMessageBox(MSG_FLAG::WARNING, message);
        break;
    }
}

void Widget::onTimeout()
{
    //获取当前数据缓冲区
    if(_timerSendBuffer.isEmpty()) return;
    if(!_loginFlag)
    {
        _timerSendBuffer.clear();
        return;
    }
    //将数据包装成json
    QJsonArray dataArray;

    for(const auto& point : _timerSendBuffer)
    {
        QJsonObject obj;
        //time是时间戳，直接传递给QCustomPlot的x会自动识别转化
        obj["time"] = point.timeStamp;
        obj["temp"] = point.temperature;
        obj["oxygen"]= point.oxygen;
        obj["tempAbnormal"] = point.tempAbnormal;
        obj["oxyAbnormal"] = point.oxyAbnormal;
        dataArray.append(obj);
    }

    QJsonObject message;
    message["cmd"] = QString::number(static_cast<int>(CMD_FLAG::UPDATA));
    message["data"] = dataArray;
    //发送给服务器
    emit sendJsonData(message);
    //清空数据缓冲区
    qDebug() << "send" << _timerSendBuffer.size() << "health data points to server";
    _timerSendBuffer.clear();
}

void Widget::keyPressEvent(QKeyEvent *e)
{
    if(e->key() == Qt::Key_F5)
    {
        QFile file(qApp->applicationDirPath() + "/../../../resource/style.qss");
        if(file.open(QFile::ReadOnly))
            this->setStyleSheet(file.readAll());
        else
            QMessageBox::warning(this, "警告", "样式读取错误，请检查文件是否存在！");
    }
    QWidget::keyPressEvent(e);
}

Widget::~Widget()
{
    if(_threadSerialPort)
    {
        _threadSerialPort->quit();
        _threadSerialPort->wait();
    }
    if(_threadTcp)
    {
        _threadTcp->quit();
        _threadTcp->wait();
    }
}
