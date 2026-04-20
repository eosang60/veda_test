#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QDoubleSpinBox;
class QPushButton;
class QTableWidget;

QT_BEGIN_NAMESPACE
class QChartView;
class QLineSeries;
class QDateTimeAxis;
class QValueAxis;
QT_END_NAMESPACE

class BodyMetricsWidget : public QWidget {
    Q_OBJECT
public:
    explicit BodyMetricsWidget(QWidget* parent = nullptr);
    void refresh();

private slots:
    void onSaveHeight();
    void onAddWeight();

private:
    QDoubleSpinBox* m_heightEdit = nullptr;
    QPushButton* m_saveHeightBtn = nullptr;

    QLabel* m_currentLabel = nullptr;
    QTableWidget* m_historyTable = nullptr;

    QDoubleSpinBox* m_weightEdit = nullptr;
    QPushButton* m_addWeightBtn = nullptr;

    QLabel* m_status = nullptr;

    QChartView* m_weightChart = nullptr;
    QChartView* m_bmiChart = nullptr;

    void rebuildCharts();
    void rebuildHistoryTable();
    void rebuildCurrentSummary();
};
