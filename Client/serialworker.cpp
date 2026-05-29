#include "serialworker.h"
#include <QSerialPort>
#include <QDebug>
#include <QByteArray>
SerialWorker::SerialWorker(QObject *parent)
    : QObject{parent}
    ,_serialPort{nullptr}
{
    _serialPort = new QSerialPort(this);//实例化一个对象
}

void SerialWorker::processBuffer()
{
    while(true)
    {
        //找到一个完整帧。
        int tIdx = _buffer.indexOf('T');
        int fIdx = _buffer.indexOf('F');
        //必须同时拥有T和F，并且T必须在F前面
        if(tIdx == -1 || fIdx == -1 || fIdx <= tIdx) return;
        //T前面的内容，血氧
        QByteArray oxyBtye = _buffer.left(tIdx);
        //F和T之间的内容，体温
        QByteArray tempByte = _buffer.mid(tIdx+1,fIdx-tIdx-1);
        double oxygen = oxyBtye.toDouble();
        double temp = tempByte.toDouble();
        emit dataReceived(oxygen, temp);//发送接收到的数据给ui显示处理
        _buffer.remove(0, fIdx+1);
    }
}

void SerialWorker::onConnectPort(const QString &portName, const int &baudRate)
{
    // qDebug() << portName << baudRate;
    if(_serialPort->isOpen())//串口已经是打开的
    {
        emit sendToMessageBox(MSG_FLAG::WARNING, "the port already open");
        return;
    }
    _serialPort->setPortName(portName);
    if(!_serialPort->open(QIODevice::ReadWrite))//ReadWrite方式打开串口
    {
        emit sendToMessageBox(MSG_FLAG::WARNING, \
        QString("open %1 error, baud rate is %2").arg(portName).arg(baudRate));
        return;
    }
    //打开成功
    emit sendLabelStatus("serialStatus", true);
    _serialPort->setBaudRate(baudRate);//设置波特率和读写方向
    _serialPort->setDataBits(QSerialPort::Data8);//数据位为8位
    _serialPort->setFlowControl(QSerialPort::NoFlowControl);//无流控制
    _serialPort->setParity(QSerialPort::NoParity);//无校验位
    _serialPort->setStopBits(QSerialPort::OneStop);//一位停止位

    //接收到可读数据后对其接受，并触发信号，进行槽函数处理
    connect(_serialPort, &QSerialPort::readyRead, this, &SerialWorker::receiveInfo);
}

void SerialWorker::onDisConnectPort()
{
    if(_serialPort->isOpen())
    {
        _serialPort->close();
    }
    emit sendLabelStatus("serialStatus", false);
}

void SerialWorker::receiveInfo()
{
    //数据全部读取到缓冲区
    _buffer.append(_serialPort->readAll());
    //对数据进行处理
    processBuffer();
}
