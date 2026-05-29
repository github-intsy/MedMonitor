#ifndef SERIALWORKER_H
#define SERIALWORKER_H

#include "cmdflag.h"
#include <QObject>
#include <QString>
class QSerialPort;
class SerialWorker : public QObject
{
    Q_OBJECT

public:
    explicit SerialWorker(QObject *parent = nullptr);
private:
    void processBuffer();//处理缓冲区的函数
signals:
    //根据不同flag创建不同提示窗口
    void sendToMessageBox(MSG_FLAG flag, const QString& message);
    //传递串口连接状态
    void sendLabelStatus(const QString& labelName,bool flag);
    //解析后的体温和血氧
    void dataReceived(double oxy, double temerature);
public slots:
    void onConnectPort(const QString& portName, const int& baudRate);//连接串口
    void onDisConnectPort();

private slots:
    void receiveInfo();//接收串口消息


private:
    QSerialPort* _serialPort;//维护一个串口
    QByteArray _buffer; //接收缓冲区
};

#endif // SERIALWORKER_H
