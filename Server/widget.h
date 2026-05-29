#ifndef WIDGET_H
#define WIDGET_H

#include "sqlworker.h"
#include <QWidget>
#include <QSqlDatabase>

class UserInformation;
class WaveformDisplay;
class tcpWorker;
class sqlWorker;
class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();
private:
    void initWidgetLayout();
    void createTcpWorkThread();
    void createSqlWorkThread();
    void connectTcpAndSql();
signals:
    void openButtonClicked();
    void closeButtonClicked();
private slots:
    void onMessageBox(sqlWorker::FLAG flag, const QString& message);
    void onOpenSuccess();
    void onCloseSuccess();
private:
    UserInformation* _userTab;
    WaveformDisplay* _waveTab;
    QThread* _tcpThread;//tcp线程
    QThread* _sqlThread;//sql线程
    tcpWorker* _tcpWorker;//工作线程
    sqlWorker* _sqlWorker;//sql线程
};
#endif // WIDGET_H
