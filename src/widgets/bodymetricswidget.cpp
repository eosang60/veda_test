#include "widgets/bodymetricswidget.h"

#include "services/bodyservice.h"
#include "session.h"

#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <QPainter>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

BodyMetricsWidget::BodyMetricsWidget(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);

    auto* heightForm = new QFormLayout();
    m_heightEdit = new QDoubleSpinBox(this);
    m_heightEdit->setRange(50.0, 260.0);
    m_heightEdit->setDecimals(1);
    m_heightEdit->setSuffix(tr(" cm"));
    m_heightEdit->setValue(170.0);
    m_saveHeightBtn = new QPushButton(tr("Save height"), this);
    auto* heightRow = new QHBoxLayout();
    heightRow->addWidget(m_heightEdit);
    heightRow->addWidget(m_saveHeightBtn);
    heightRow->addStretch();
    heightForm->addRow(tr("Height"), heightRow);
    outer->addLayout(heightForm);

    m_currentLabel = new QLabel(this);
    outer->addWidget(m_currentLabel);

    auto* addRow = new QHBoxLayout();
    addRow->addWidget(new QLabel(tr("New weight:"), this));
    m_weightEdit = new QDoubleSpinBox(this);
    m_weightEdit->setRange(20.0, 500.0);
    m_weightEdit->setDecimals(1);
    m_weightEdit->setSuffix(tr(" kg"));
    m_weightEdit->setValue(70.0);
    m_addWeightBtn = new QPushButton(tr("Add record"), this);
    addRow->addWidget(m_weightEdit);
    addRow->addWidget(m_addWeightBtn);
    addRow->addStretch();
    outer->addLayout(addRow);

    m_historyTable = new QTableWidget(this);
    m_historyTable->setColumnCount(3);
    m_historyTable->setHorizontalHeaderLabels({tr("Date"), tr("Weight kg"), tr("BMI")});
    m_historyTable->horizontalHeader()->setStretchLastSection(true);
    m_historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_historyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    outer->addWidget(m_historyTable);

    auto* chartRow = new QHBoxLayout();
    m_weightChart = new QChartView(this);
    m_weightChart->setRenderHint(QPainter::Antialiasing, false);
    m_bmiChart = new QChartView(this);
    m_bmiChart->setRenderHint(QPainter::Antialiasing, false);
    m_weightChart->setMinimumHeight(180);
    m_bmiChart->setMinimumHeight(180);
    chartRow->addWidget(m_weightChart);
    chartRow->addWidget(m_bmiChart);
    outer->addLayout(chartRow);

    m_status = new QLabel(this);
    outer->addWidget(m_status);

    connect(m_saveHeightBtn, &QPushButton::clicked, this, &BodyMetricsWidget::onSaveHeight);
    connect(m_addWeightBtn, &QPushButton::clicked, this, &BodyMetricsWidget::onAddWeight);
}

void BodyMetricsWidget::refresh() {
    const auto& s = Session::instance();
    if (!s.loggedIn()) {
        m_currentLabel->setText(tr("Not logged in."));
        m_historyTable->setRowCount(0);
        return;
    }
    const double h = BodyService::getHeight(s.userId());
    if (h > 0.0) m_heightEdit->setValue(h);
    rebuildCurrentSummary();
    rebuildHistoryTable();
    rebuildCharts();
}

void BodyMetricsWidget::onSaveHeight() {
    m_status->clear();
    const auto& s = Session::instance();
    if (!s.loggedIn()) return;
    if (!BodyService::setHeight(s.userId(), m_heightEdit->value())) {
        m_status->setText(tr("Save height failed."));
        return;
    }
    m_status->setText(tr("Height saved."));
    rebuildCurrentSummary();
    rebuildHistoryTable();
    rebuildCharts();
}

void BodyMetricsWidget::onAddWeight() {
    m_status->clear();
    const auto& s = Session::instance();
    if (!s.loggedIn()) return;
    const auto r = BodyService::addRecord(s.userId(), m_weightEdit->value());
    if (!r.ok) { m_status->setText(tr("Add failed: %1").arg(r.error)); return; }
    rebuildCurrentSummary();
    rebuildHistoryTable();
    rebuildCharts();
}

void BodyMetricsWidget::rebuildCurrentSummary() {
    const auto& s = Session::instance();
    const double h = BodyService::getHeight(s.userId());
    BodyRecord latest;
    const bool hasLatest = BodyService::latestRecord(s.userId(), &latest);
    if (!hasLatest) {
        m_currentLabel->setText(tr("Height: %1 cm   Latest weight: -   BMI: -   Status: -")
                                    .arg(h, 0, 'f', 1));
        return;
    }
    m_currentLabel->setText(
        tr("Height: %1 cm   Latest weight: %2 kg   BMI: %3   Status: %4")
            .arg(h, 0, 'f', 1)
            .arg(latest.weightKg, 0, 'f', 1)
            .arg(latest.bmi, 0, 'f', 2)
            .arg(BodyService::bmiStatus(latest.bmi)));
}

void BodyMetricsWidget::rebuildHistoryTable() {
    const auto recs = BodyService::listRecords(Session::instance().userId());
    m_historyTable->setRowCount(recs.size());
    for (int i = 0; i < recs.size(); ++i) {
        const auto& b = recs[i];
        m_historyTable->setItem(i, 0, new QTableWidgetItem(b.recordedAt));
        m_historyTable->setItem(i, 1, new QTableWidgetItem(QString::number(b.weightKg, 'f', 1)));
        m_historyTable->setItem(i, 2, new QTableWidgetItem(QString::number(b.bmi, 'f', 2)));
    }
}

void BodyMetricsWidget::rebuildCharts() {
    const auto recs = BodyService::listRecords(Session::instance().userId());

    auto buildChart = [&](QChartView* view, const QString& title,
                          double (*valueOf)(const BodyRecord&)) {
        auto* chart = new QChart();
        chart->setTitle(title);
        chart->legend()->setVisible(false);

        auto* series = new QLineSeries();
        double vMin = 0.0, vMax = 0.0;
        qint64 tMin = 0, tMax = 0;
        for (int i = 0; i < recs.size(); ++i) {
            const auto& b = recs[i];
            const auto dt = QDateTime::fromString(b.recordedAt, Qt::ISODate);
            if (!dt.isValid()) continue;
            const qint64 ms = dt.toMSecsSinceEpoch();
            const double v = valueOf(b);
            series->append(static_cast<double>(ms), v);
            if (i == 0 || v < vMin) vMin = v;
            if (i == 0 || v > vMax) vMax = v;
            if (i == 0 || ms < tMin) tMin = ms;
            if (i == 0 || ms > tMax) tMax = ms;
        }
        chart->addSeries(series);

        auto* axisX = new QDateTimeAxis();
        axisX->setFormat("MM-dd");
        axisX->setTitleText(QString());
        chart->addAxis(axisX, Qt::AlignBottom);
        series->attachAxis(axisX);

        auto* axisY = new QValueAxis();
        axisY->setTitleText(QString());
        chart->addAxis(axisY, Qt::AlignLeft);
        series->attachAxis(axisY);

        if (!recs.isEmpty()) {
            const double pad = std::max(0.5, (vMax - vMin) * 0.1);
            axisY->setRange(vMin - pad, vMax + pad);
            if (tMin == tMax) tMax = tMin + 3600 * 1000;
            axisX->setRange(QDateTime::fromMSecsSinceEpoch(tMin),
                            QDateTime::fromMSecsSinceEpoch(tMax));
        }

        view->setChart(chart);
    };

    buildChart(m_weightChart, tr("Weight history"),
               [](const BodyRecord& b) { return b.weightKg; });
    buildChart(m_bmiChart, tr("BMI history"),
               [](const BodyRecord& b) { return b.bmi; });
}
