#ifndef WAVEFORMDISPLAY_H
#define WAVEFORMDISPLAY_H

#include <QWidget>
#include "cmdflag.h"

class QTableWidget;
class QCustomPlot;

class WaveformDisplay : public QWidget
{
    Q_OBJECT
public:
    explicit WaveformDisplay(QWidget *parent = nullptr);

private:
    void initLayout();

signals:
    void requestHealthData(const QString& username, qint64 startTime, qint64 endTime);//查询user_id时间a->b之间的数据

public slots:
    void onhealthDataResult(const QList<HealthData>& data, const QString& username);

private slots:
    void onDisplayPlot();

private:
    QTableWidget* _table;
    QCustomPlot* _tempPlot;
    QCustomPlot* _oxyPlot;
};

#endif // WAVEFORMDISPLAY_H
