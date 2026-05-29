#include "waveformdisplay.h"
#include "qcustomplot.h"
#include <Qlabel>
#include <QLineEdit>
#include <QDateTimeEdit>
#include <QDateTime>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
WaveformDisplay::WaveformDisplay(QWidget *parent)
    : QWidget{parent}
    ,_table{nullptr}
    ,_tempPlot{nullptr}
    ,_oxyPlot{nullptr}
{
    initLayout();
}

void WaveformDisplay::initLayout()
{
    QHBoxLayout* firstRow = new QHBoxLayout;
    QHBoxLayout* secondRow = new QHBoxLayout;
    QVBoxLayout* list = new QVBoxLayout;
    QVBoxLayout* gLayout = new QVBoxLayout(this);
    QLabel* username = new QLabel("Username:");
    QLineEdit* usernameEdit = new QLineEdit;
    QLabel* startTime = new QLabel("Start time:");
    QDateTimeEdit* startEdit = new QDateTimeEdit;
    QLabel* endTime = new QLabel("End time:");
    QDateTimeEdit* endEdit = new QDateTimeEdit;
    QPushButton* query = new QPushButton("Query data");
    QPushButton* display = new QPushButton("Waveform display");

    _table = new QTableWidget;
    _tempPlot = new QCustomPlot;
    _oxyPlot = new QCustomPlot;
    QSharedPointer<QCPAxisTickerDateTime> dateTicker(new QCPAxisTickerDateTime);
    double currentTime = QDateTime::currentDateTime().toMSecsSinceEpoch();
    double left = currentTime;
    double right = currentTime+30.0;

    QCPGraph* tempGraph = _tempPlot->addGraph();
    QCPGraph* tempAbnormal = _tempPlot->addGraph();
    QCPGraph* oxyGraph = _oxyPlot->addGraph();
    QCPGraph* oxyAbnormal = _oxyPlot->addGraph();
    tempGraph->setPen(QPen(Qt::blue, 1));
    tempGraph->setScatterStyle(QCPScatterStyle::ssDisc);
    oxyGraph->setPen(QPen(Qt::blue, 1));
    oxyGraph->setScatterStyle(QCPScatterStyle::ssDisc);

    tempAbnormal->setPen(QPen(Qt::red, 2));
    tempAbnormal->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssDisc));
    tempAbnormal->setLineStyle(QCPGraph::lsNone);
    oxyAbnormal->setPen(QPen(Qt::red, 2));
    oxyAbnormal->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssDisc));
    oxyAbnormal->setLineStyle(QCPGraph::lsNone);

    _table->setColumnCount(6);
    QStringList headers = {"Username", "Time", "Temperature", "T/status", "Oxygen", "O/status"};
    _table->setHorizontalHeaderLabels(headers);
    _table->resizeColumnsToContents();
    _table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    _table->verticalHeader()->setVisible(false);

    startEdit->setDisplayFormat("yyyy-MM-dd HH:mm");
    endEdit->setDisplayFormat("yyyy-MM-dd HH:mm");
    startEdit->setDateTime(QDateTime::currentDateTime().addDays(-1));
    endEdit->setDateTime(QDateTime::currentDateTime());
    startEdit->setCalendarPopup(true);
    endEdit->setCalendarPopup(true);

    dateTicker->setDateTimeFormat("hh:mm:ss");
    _tempPlot->yAxis->setLabel("Temperature/℃");
    _tempPlot->yAxis->setRange(0,100);
    _tempPlot->xAxis->setLabel("Time");
    _tempPlot->xAxis->setTicker(dateTicker);
    _tempPlot->xAxis->setRange(left, right);
    _oxyPlot->yAxis->setLabel("blood oxygen/%");
    _oxyPlot->yAxis->setRange(0,100);
    _oxyPlot->xAxis->setLabel("Time");
    _oxyPlot->xAxis->setTicker(dateTicker);
    _oxyPlot->xAxis->setRange(left,right);
    usernameEdit->setMinimumWidth(100);

    _tempPlot->setInteractions(QCP::iRangeDrag |
                         QCP::iRangeZoom |
                         QCP::iSelectAxes |
                         QCP::iSelectPlottables);
    _tempPlot->axisRect()->setRangeDrag(Qt::Horizontal | Qt::Vertical);
    _tempPlot->axisRect()->setRangeZoom(Qt::Horizontal | Qt::Vertical);
    _tempPlot->axisRect()->setRangeZoomFactor(0.85);

    _oxyPlot->setInteractions(QCP::iRangeDrag |
                         QCP::iRangeZoom |
                         QCP::iSelectAxes |
                         QCP::iSelectPlottables);
    _oxyPlot->axisRect()->setRangeDrag(Qt::Horizontal | Qt::Vertical);
    _oxyPlot->axisRect()->setRangeZoom(Qt::Horizontal | Qt::Vertical);
    _oxyPlot->axisRect()->setRangeZoomFactor(0.85);

    //点击查询，获取username，startTime，endTime，在左侧显示数据条目
    connect(query, &QPushButton::clicked, this, [=](){
        QString name = usernameEdit->text();
        qint64 start = startEdit->dateTime().toMSecsSinceEpoch();
        qint64 end = endEdit->dateTime().toMSecsSinceEpoch();
        //通过name查询从start到end期间所有的用户userId的数据，显示出现
        emit requestHealthData(name, start, end);
    });

    connect(display, &QPushButton::clicked, this, &WaveformDisplay::onDisplayPlot);
    //点击显示折线图，获取QTableWidget中的所有数据显示在QCustomPlot
    firstRow->addWidget(username);
    firstRow->addWidget(usernameEdit);
    firstRow->addWidget(startTime);
    firstRow->addWidget(startEdit);
    firstRow->addWidget(endTime);
    firstRow->addWidget(endEdit);
    firstRow->addWidget(query);
    firstRow->addWidget(display);

    list->addWidget(_tempPlot);
    list->addWidget(_oxyPlot);

    secondRow->addWidget(_table);
    secondRow->addLayout(list);
    secondRow->setStretch(0, 50);
    secondRow->setStretch(1, 50);

    gLayout->addLayout(firstRow);
    gLayout->addLayout(secondRow);

}

void WaveformDisplay::onhealthDataResult(const QList<HealthData> &data, const QString& username)
{
    //设置行数
    _table->setRowCount(data.size());
    for(int i = 0; i < data.size(); ++i)
    {
        const HealthData& item = data[i];
        QDateTime dt = QDateTime::fromMSecsSinceEpoch(item.timestamp) ;
        QTableWidgetItem* name = new QTableWidgetItem(username);
        QTableWidgetItem* time = new QTableWidgetItem(dt.toLocalTime().toString("yyyy-MM-dd hh:mm:ss.zzz"));
        QTableWidgetItem* temp = new QTableWidgetItem(QString::number(item.temperature));
        QTableWidgetItem* oxy = new QTableWidgetItem(QString::number(item.oxygen));
        QTableWidgetItem* tAb = new QTableWidgetItem(item.tempAbnormal ? "Abnormal" : "Normal");
        QTableWidgetItem* oAb = new QTableWidgetItem(item.oxyAbnormal ? "Abnormal" : "Normal");
        name->setFlags(name->flags() & ~Qt::ItemIsEnabled);
        time->setFlags(time->flags() & ~Qt::ItemIsEnabled);
        temp->setFlags(temp->flags() & ~Qt::ItemIsEnabled);
        oxy->setFlags(oxy->flags() & ~Qt::ItemIsEnabled);
        tAb->setFlags(tAb->flags() & ~Qt::ItemIsEnabled);
        oAb->setFlags(oAb->flags() & ~Qt::ItemIsEnabled);
        _table->setItem(i, 0, name);
        _table->setItem(i, 1, time);
        _table->setItem(i, 2, temp);
        _table->setItem(i, 3, tAb);
        _table->setItem(i, 4, oxy);
        _table->setItem(i, 5, oAb);
    }
}

void WaveformDisplay::onDisplayPlot()
{
    _tempPlot->graph(0)->data()->clear();
    _tempPlot->graph(1)->data()->clear();

    _oxyPlot->graph(0)->data()->clear();
    _oxyPlot->graph(1)->data()->clear();
    double firstTime = 0;
    double lastTime = 0;
    for(int i = 0; i < _table->rowCount(); ++i)
    {
        QDateTime dt = QDateTime::fromString(_table->item(i,1)->text(), "yyyy-MM-dd hh:mm:ss.zzz");
        double currentTime = dt.toMSecsSinceEpoch()/1000.0;
        double temp = _table->item(i, 2)->text().toDouble();
        double oxy = _table->item(i, 4)->text().toDouble();
        bool tAb = (_table->item(i, 3)->text() == "Abnormal");
        bool oAb = (_table->item(i, 5)->text() == "Abnormal");
        _tempPlot->graph(0)->addData(currentTime, temp);
        _oxyPlot->graph(0)->addData(currentTime, oxy);

        if(tAb) _tempPlot->graph(1)->addData(currentTime, temp);
        if(oAb) _oxyPlot->graph(1)->addData(currentTime, oxy);
        if(i == 0)
            firstTime = currentTime;

        lastTime = currentTime;
    }
    _tempPlot->xAxis->setRange(firstTime, lastTime);
    _oxyPlot->xAxis->setRange(firstTime, lastTime);
    //设置完需要刷新图标
    _tempPlot->replot();
    _oxyPlot->replot();
}
