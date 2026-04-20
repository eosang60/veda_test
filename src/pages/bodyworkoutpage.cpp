#include "pages/bodyworkoutpage.h"

#include "widgets/bodymetricswidget.h"
#include "widgets/workoutsessionwidget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

BodyWorkoutPage::BodyWorkoutPage(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);

    auto* header = new QHBoxLayout();
    header->addWidget(new QLabel(tr("Body / Workout"), this));
    auto* backBtn = new QPushButton(tr("Back"), this);
    header->addStretch();
    header->addWidget(backBtn);
    outer->addLayout(header);

    m_tabs = new QTabWidget(this);
    m_body = new BodyMetricsWidget(this);
    m_workout = new WorkoutSessionWidget(this);
    m_tabs->addTab(m_body, tr("Body metrics"));
    m_tabs->addTab(m_workout, tr("Workout session"));
    outer->addWidget(m_tabs);

    connect(backBtn, &QPushButton::clicked, this, &BodyWorkoutPage::backRequested);
    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int){ refresh(); });
}

void BodyWorkoutPage::refresh() {
    if (m_tabs->currentWidget() == m_body) {
        m_body->refresh();
    } else if (m_tabs->currentWidget() == m_workout) {
        m_workout->refresh();
    }
}

void BodyWorkoutPage::startWithRoutine(int routineId) {
    m_tabs->setCurrentWidget(m_workout);
    m_workout->startWithRoutine(routineId);
}
