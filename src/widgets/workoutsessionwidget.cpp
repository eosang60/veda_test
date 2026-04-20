#include "widgets/workoutsessionwidget.h"

#include "dialogs/exercisepickerdialog.h"
#include "dialogs/routineitemdialog.h"
#include "models/exercise.h"
#include "models/routine.h"
#include "models/workoutsession.h"
#include "models/workoutset.h"
#include "services/exerciseservice.h"
#include "services/routineservice.h"
#include "services/workoutservice.h"
#include "session.h"

#include <QComboBox>
#include <QDateTime>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

WorkoutSessionWidget::WorkoutSessionWidget(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);

    auto* topRow = new QHBoxLayout();
    topRow->addWidget(new QLabel(tr("Routine:"), this));
    m_routineCombo = new QComboBox(this);
    topRow->addWidget(m_routineCombo);
    m_startBtn = new QPushButton(tr("Start workout"), this);
    m_stopBtn = new QPushButton(tr("Stop workout"), this);
    topRow->addWidget(m_startBtn);
    topRow->addWidget(m_stopBtn);
    topRow->addStretch();
    outer->addLayout(topRow);

    m_activeLabel = new QLabel(this);
    outer->addWidget(m_activeLabel);

    auto* timeForm = new QFormLayout();
    m_startedAtLabel = new QLabel(this);
    m_endedAtLabel = new QLabel(this);
    m_elapsedLabel = new QLabel(this);
    timeForm->addRow(tr("Started at"), m_startedAtLabel);
    timeForm->addRow(tr("Ended at"), m_endedAtLabel);
    timeForm->addRow(tr("Elapsed"), m_elapsedLabel);
    outer->addLayout(timeForm);

    m_setsTable = new QTableWidget(this);
    m_setsTable->setColumnCount(5);
    m_setsTable->setHorizontalHeaderLabels(
        {tr("Exercise"), tr("Set"), tr("Reps"), tr("Weight kg"), tr("Lifted kg")});
    m_setsTable->horizontalHeader()->setStretchLastSection(true);
    m_setsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_setsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_setsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    outer->addWidget(m_setsTable);

    auto* setBtns = new QHBoxLayout();
    m_addSetBtn = new QPushButton(tr("Add set"), this);
    m_removeSetBtn = new QPushButton(tr("Remove set"), this);
    setBtns->addWidget(m_addSetBtn);
    setBtns->addWidget(m_removeSetBtn);
    setBtns->addStretch();
    outer->addLayout(setBtns);

    m_summary = new QLabel(this);
    outer->addWidget(m_summary);

    m_status = new QLabel(this);
    outer->addWidget(m_status);

    m_timer = new QTimer(this);
    m_timer->setInterval(1000);

    connect(m_startBtn, &QPushButton::clicked, this, &WorkoutSessionWidget::onStart);
    connect(m_stopBtn, &QPushButton::clicked, this, &WorkoutSessionWidget::onStop);
    connect(m_addSetBtn, &QPushButton::clicked, this, &WorkoutSessionWidget::onAddSet);
    connect(m_removeSetBtn, &QPushButton::clicked, this, &WorkoutSessionWidget::onRemoveSet);
    connect(m_timer, &QTimer::timeout, this, &WorkoutSessionWidget::onTimerTick);
}

void WorkoutSessionWidget::populateRoutineCombo() {
    m_routineCombo->clear();
    m_routineCombo->addItem(tr("(none)"), 0);
    const auto rs = RoutineService::listForUser(Session::instance().userId());
    for (const auto& r : rs) m_routineCombo->addItem(r.name, r.id);
}

void WorkoutSessionWidget::refresh() {
    m_status->clear();
    m_summary->clear();
    const auto& s = Session::instance();
    if (!s.loggedIn()) {
        m_activeLabel->setText(tr("Not logged in."));
        updateControlsForActive(false);
        return;
    }
    populateRoutineCombo();

    const int activeId = WorkoutService::activeSessionId(s.userId());
    m_currentSessionId = activeId;

    if (activeId > 0) {
        WorkoutSession ws;
        WorkoutService::getSession(activeId, &ws);
        m_activeLabel->setText(tr("Active session #%1").arg(activeId));
        m_startedAtLabel->setText(ws.startedAt);
        m_endedAtLabel->setText("-");
        const int comboIdx = m_routineCombo->findData(ws.routineId);
        m_routineCombo->setCurrentIndex(comboIdx >= 0 ? comboIdx : 0);
        m_routineCombo->setEnabled(false);
        updateControlsForActive(true);
        m_timer->start();
        onTimerTick();
    } else {
        m_activeLabel->setText(tr("No active session."));
        m_startedAtLabel->setText("-");
        m_endedAtLabel->setText("-");
        m_elapsedLabel->setText("00:00:00");
        m_routineCombo->setEnabled(true);
        updateControlsForActive(false);
        m_timer->stop();
    }
    reloadSets();
}

void WorkoutSessionWidget::updateControlsForActive(bool active) {
    m_startBtn->setEnabled(!active);
    m_stopBtn->setEnabled(active);
    m_addSetBtn->setEnabled(active);
    m_removeSetBtn->setEnabled(active);
}

void WorkoutSessionWidget::startWithRoutine(int routineId) {
    const auto& s = Session::instance();
    if (!s.loggedIn()) { m_status->setText(tr("Not logged in.")); return; }
    if (WorkoutService::activeSessionId(s.userId()) > 0) {
        refresh();
        m_status->setText(tr("A workout session is already active. Stop it before starting a new one."));
        return;
    }
    const auto r = WorkoutService::startSession(s.userId(), routineId);
    if (!r.ok) { refresh(); m_status->setText(tr("Start failed: %1").arg(r.error)); return; }
    refresh();
    m_status->setText(tr("Started session from routine."));
}

void WorkoutSessionWidget::onStart() {
    const auto& s = Session::instance();
    if (!s.loggedIn()) { m_status->setText(tr("Not logged in.")); return; }
    const int routineId = m_routineCombo->currentData().toInt();
    const auto r = WorkoutService::startSession(s.userId(), routineId);
    if (!r.ok) { m_status->setText(tr("Start failed: %1").arg(r.error)); return; }
    refresh();
}

void WorkoutSessionWidget::onStop() {
    if (m_currentSessionId <= 0) { m_status->setText(tr("No active session.")); return; }
    const auto ret = QMessageBox::question(this, tr("Stop"),
                                           tr("Stop the current workout?"),
                                           QMessageBox::Yes | QMessageBox::No,
                                           QMessageBox::No);
    if (ret != QMessageBox::Yes) return;
    const auto r = WorkoutService::stopSession(m_currentSessionId);
    if (!r.ok) { m_status->setText(tr("Stop failed: %1").arg(r.error)); return; }
    m_timer->stop();
    m_summary->setText(tr("Total lifted: %1 kg   Estimated kcal: %2   Duration: %3 s")
                           .arg(r.totalKg, 0, 'f', 1)
                           .arg(r.totalKcal, 0, 'f', 1)
                           .arg(r.durationSeconds, 0, 'f', 0));
    m_currentSessionId = 0;
    refresh();
}

void WorkoutSessionWidget::onAddSet() {
    if (m_currentSessionId <= 0) return;
    ExercisePickerDialog picker(this);
    if (picker.exec() != QDialog::Accepted) return;
    const int exerciseId = picker.selectedExerciseId();
    if (exerciseId <= 0) return;

    Exercise e;
    ExerciseService::findById(exerciseId, &e);

    RoutineItemDialog dlg(this);
    dlg.setWindowTitle(tr("Log set"));
    dlg.setExerciseName(e.name);
    dlg.setValues(0, 10, 0.0);  // sets field is unused for logging
    if (dlg.exec() != QDialog::Accepted) return;

    const auto r = WorkoutService::addSet(m_currentSessionId, exerciseId,
                                          dlg.reps(), dlg.weightKg());
    if (!r.ok) { m_status->setText(tr("Add set failed: %1").arg(r.error)); return; }
    reloadSets();
}

void WorkoutSessionWidget::onRemoveSet() {
    const int row = m_setsTable->currentRow();
    if (row < 0) return;
    auto* it = m_setsTable->item(row, 0);
    if (!it) return;
    const int setId = it->data(Qt::UserRole).toInt();
    const auto r = WorkoutService::removeSet(setId);
    if (!r.ok) { m_status->setText(tr("Remove failed: %1").arg(r.error)); return; }
    reloadSets();
}

void WorkoutSessionWidget::onTimerTick() {
    if (m_currentSessionId <= 0) return;
    WorkoutSession ws;
    if (!WorkoutService::getSession(m_currentSessionId, &ws)) return;
    const auto start = QDateTime::fromString(ws.startedAt, Qt::ISODate);
    if (!start.isValid()) return;
    const qint64 elapsed = start.secsTo(QDateTime::currentDateTimeUtc());
    const qint64 hh = elapsed / 3600;
    const qint64 mm = (elapsed % 3600) / 60;
    const qint64 ss = elapsed % 60;
    m_elapsedLabel->setText(QString::asprintf("%02lld:%02lld:%02lld",
                                              static_cast<long long>(hh),
                                              static_cast<long long>(mm),
                                              static_cast<long long>(ss)));
}

void WorkoutSessionWidget::reloadSets() {
    m_setsTable->setRowCount(0);
    if (m_currentSessionId <= 0) return;
    const auto sets = WorkoutService::listSets(m_currentSessionId);
    m_setsTable->setRowCount(sets.size());
    for (int i = 0; i < sets.size(); ++i) {
        const auto& s = sets[i];
        Exercise e;
        ExerciseService::findById(s.exerciseId, &e);
        auto* nameItem = new QTableWidgetItem(e.name);
        nameItem->setData(Qt::UserRole, s.id);
        m_setsTable->setItem(i, 0, nameItem);
        m_setsTable->setItem(i, 1, new QTableWidgetItem(QString::number(s.setNo)));
        m_setsTable->setItem(i, 2, new QTableWidgetItem(QString::number(s.reps)));
        m_setsTable->setItem(i, 3, new QTableWidgetItem(QString::number(s.weightKg, 'f', 1)));
        m_setsTable->setItem(i, 4, new QTableWidgetItem(
                                      QString::number(s.weightKg * s.reps, 'f', 1)));
    }
}
