#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QGroupBox>
#include <QKeyEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QTimer>
#include <QMouseEvent>
#include <QString>
#include "qcustomplot.h"
#include "serialworker.h"
#include "cmdflag.h"
class QGroupBox;
class QKeyEvent;
class SerialWorker;
class QThread;
class tcpConnect;
class Widget : public QWidget
{
    Q_OBJECT
private:
    struct HealthDataPoint
    {
        qint64 timeStamp;
        double temperature;
        double oxygen;
        bool tempAbnormal;
        bool oxyAbnormal;
    };
public:
    Widget(QWidget *parent = nullptr);
    ~Widget();
private:
    //初始化界面控件布局
    void initWidgetLayout();
    //创建盒子内控件
    void createSerialBoxGroup();
    void createUserBoxGroup();
    void createRealtimeBoxGroup();
    void createDataBoxGroup();
    void createAbnormalBoxGroup();
    void createWorkerSerialPortThread();
    void createWorkerTcpThread();
    void loadStyleFile();
    void sendCommand(QLineEdit* id, QLineEdit* password, CMD_FLAG cmd, const QString& warningMsg ="");
signals:
    void connectPort(const QString& portName, const int& baudRate);//连接串口
    void disconnectPort();
    void connectServer();
    void sendJsonData(const QJsonObject& data);
private slots:
    void onMessageBox(MSG_FLAG flag, const QString& message);
    void onLabelStatus(const QString& labelName, bool flag);
    void onDataReceived(double oxy, double temp);
    void onServerMessage(QJsonObject obj);
    void onTimeout();
private:
    void keyPressEvent(QKeyEvent* e) override;

private:
    QGroupBox* _serialPortSettings;//设置串口的通信参数
    QGroupBox* _userLogin;//与服务端通信的参数
    QGroupBox* _realTimeData;//显示当前的具体参数
    QGroupBox* _dataWaveForm;//显示血氧体温波形图
    QGroupBox* _abnormalValueAlarm;//正常区间盒子
    QThread* _threadSerialPort;//用于通信的数据处理，子线程
    SerialWorker* _workerSerialPort;//工作线程
    QThread* _threadTcp;//和服务端通信的tcp线程
    tcpConnect* _workerTcp;//处理tcp数据的工作线程
    QLabel* _temperatureNums;//温度数据显示
    QLabel* _oxygenNums;//血氧数据显示
    QCustomPlot* _tempPlot;//体温折线图
    QCustomPlot* _oxyPlot;//血氧折线图
    QTimer* _timer;//定时x秒同步一次数据
    double _miniTemp;//设置的最低体温（正常）
    double _maxiTemp;//设置的最高体温（正常）
    double _miniOxygen;//设置的最低血氧值（正常）
    double _maxiOxygen;//设置的最高血氧值（正常）
    bool _loginFlag;//登陆状态标志位

    QVector<HealthDataPoint> _timerSendBuffer;//存储时钟缓冲区

};
#endif // WIDGET_H
