#include "dialogs/routinedetaildialog.h"

#include "models/exercise.h"
#include "models/routine.h"
#include "models/routineitem.h"
#include "services/exerciseservice.h"
#include "services/routineservice.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
QString dayText(int dow) {
    switch (dow) {
    case 1: return QObject::tr("Mon");
    case 2: return QObject::tr("Tue");
    case 3: return QObject::tr("Wed");
    case 4: return QObject::tr("Thu");
    case 5: return QObject::tr("Fri");
    case 6: return QObject::tr("Sat");
    case 7: return QObject::tr("Sun");
    default: return QObject::tr("Any day");
    }
}
}

RoutineDetailDialog::RoutineDetailDialog(int routineId, QWidget* parent)
    : QDialog(parent), m_routineId(routineId) {
    setWindowTitle(tr("Today's routine"));
    resize(560, 420);

    auto* outer = new QVBoxLayout(this);

    auto* form = new QFormLayout();
    m_nameLabel = new QLabel(this);
    m_dayLabel = new QLabel(this);
    m_activeLabel = new QLabel(this);
    form->addRow(tr("Name"), m_nameLabel);
    form->addRow(tr("Day"), m_dayLabel);
    form->addRow(tr("Active"), m_activeLabel);
    outer->addLayout(form);

    outer->addWidget(new QLabel(tr("Items"), this));
    m_itemsTable = new QTableWidget(this);
    m_itemsTable->setColumnCount(5);
    m_itemsTable->setHorizontalHeaderLabels(
        {tr("#"), tr("Exercise"), tr("Sets"), tr("Reps"), tr("Weight kg")});
    m_itemsTable->horizontalHeader()->setStretchLastSection(true);
    m_itemsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_itemsTable->setSelectionMode(QAbstractItemView::NoSelection);
    outer->addWidget(m_itemsTable);

    auto* btnRow = new QHBoxLayout();
    m_startBtn = new QPushButton(tr("Start workout from this routine"), this);
    auto* closeBtn = new QPushButton(tr("Close"), this);
    btnRow->addWidget(m_startBtn);
    btnRow->addStretch();
    btnRow->addWidget(closeBtn);
    outer->addLayout(btnRow);

    connect(m_startBtn, &QPushButton::clicked, this, &RoutineDetailDialog::onStartWorkout);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);

    loadData();
}

void RoutineDetailDialog::loadData() {
    Routine r;
    if (!RoutineService::getRoutine(m_routineId, &r)) {
        m_nameLabel->setText(tr("(missing)"));
        m_dayLabel->setText("-");
        m_activeLabel->setText("-");
        m_startBtn->setEnabled(false);
        return;
    }
    m_nameLabel->setText(r.name);
    m_dayLabel->setText(dayText(r.dayOfWeek));
    m_activeLabel->setText(r.isActive ? tr("yes") : tr("no"));

    const auto items = RoutineService::listItems(m_routineId);
    m_itemsTable->setRowCount(items.size());
    for (int i = 0; i < items.size(); ++i) {
        const auto& it = items[i];
        Exercise e;
        ExerciseService::findById(it.exerciseId, &e);
        m_itemsTable->setItem(i, 0, new QTableWidgetItem(QString::number(it.position)));
        m_itemsTable->setItem(i, 1, new QTableWidgetItem(e.name));
        m_itemsTable->setItem(i, 2, new QTableWidgetItem(QString::number(it.targetSets)));
        m_itemsTable->setItem(i, 3, new QTableWidgetItem(QString::number(it.targetReps)));
        m_itemsTable->setItem(i, 4, new QTableWidgetItem(QString::number(it.targetWeightKg, 'f', 1)));
    }
    m_startBtn->setEnabled(!items.isEmpty() && r.isActive);
    if (items.isEmpty()) {
        m_startBtn->setToolTip(tr("Routine has no items."));
    }
}

void RoutineDetailDialog::onStartWorkout() {
    m_startRequested = true;
    accept();
}
