#include "pages/routinepage.h"

#include "dialogs/exercisepickerdialog.h"
#include "dialogs/routineitemdialog.h"
#include "models/exercise.h"
#include "models/routine.h"
#include "models/routineitem.h"
#include "services/exerciseservice.h"
#include "services/routineservice.h"
#include "session.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace {
QString dayName(int dow) {
    switch (dow) {
    case 1: return QObject::tr("Mon");
    case 2: return QObject::tr("Tue");
    case 3: return QObject::tr("Wed");
    case 4: return QObject::tr("Thu");
    case 5: return QObject::tr("Fri");
    case 6: return QObject::tr("Sat");
    case 7: return QObject::tr("Sun");
    default: return QObject::tr("None");
    }
}
}

RoutinePage::RoutinePage(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);

    auto* header = new QHBoxLayout();
    header->addWidget(new QLabel(tr("Routines"), this));
    auto* backBtn = new QPushButton(tr("Back"), this);
    header->addStretch();
    header->addWidget(backBtn);
    outer->addLayout(header);
    connect(backBtn, &QPushButton::clicked, this, &RoutinePage::backRequested);

    auto* splitter = new QSplitter(this);

    // left: routine list
    auto* left = new QWidget(splitter);
    auto* leftLay = new QVBoxLayout(left);
    m_routineList = new QListWidget(left);
    leftLay->addWidget(m_routineList);
    auto* leftBtns = new QHBoxLayout();
    m_newRoutineBtn = new QPushButton(tr("New routine"), left);
    leftBtns->addWidget(m_newRoutineBtn);
    leftBtns->addStretch();
    leftLay->addLayout(leftBtns);
    splitter->addWidget(left);

    // right: details + items
    auto* right = new QWidget(splitter);
    auto* rightLay = new QVBoxLayout(right);

    auto* form = new QFormLayout();
    m_nameEdit = new QLineEdit(right);
    m_dayCombo = new QComboBox(right);
    for (int d = 0; d <= 7; ++d) m_dayCombo->addItem(dayName(d), d);
    m_activeCheck = new QCheckBox(tr("Active"), right);
    m_activeCheck->setChecked(true);
    form->addRow(tr("Name"), m_nameEdit);
    form->addRow(tr("Day"), m_dayCombo);
    form->addRow(tr(""), m_activeCheck);
    rightLay->addLayout(form);

    auto* routineBtns = new QHBoxLayout();
    m_saveRoutineBtn = new QPushButton(tr("Save routine"), right);
    m_deleteRoutineBtn = new QPushButton(tr("Delete routine"), right);
    routineBtns->addWidget(m_saveRoutineBtn);
    routineBtns->addWidget(m_deleteRoutineBtn);
    routineBtns->addStretch();
    rightLay->addLayout(routineBtns);

    rightLay->addWidget(new QLabel(tr("Items"), right));
    m_itemsTable = new QTableWidget(right);
    m_itemsTable->setColumnCount(5);
    m_itemsTable->setHorizontalHeaderLabels({tr("#"), tr("Exercise"), tr("Sets"), tr("Reps"), tr("Weight kg")});
    m_itemsTable->horizontalHeader()->setStretchLastSection(true);
    m_itemsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_itemsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_itemsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    rightLay->addWidget(m_itemsTable);

    auto* itemBtns = new QHBoxLayout();
    m_addItemBtn = new QPushButton(tr("Add item"), right);
    m_editItemBtn = new QPushButton(tr("Edit item"), right);
    m_removeItemBtn = new QPushButton(tr("Remove item"), right);
    m_upBtn = new QPushButton(tr("Up"), right);
    m_downBtn = new QPushButton(tr("Down"), right);
    itemBtns->addWidget(m_addItemBtn);
    itemBtns->addWidget(m_editItemBtn);
    itemBtns->addWidget(m_removeItemBtn);
    itemBtns->addWidget(m_upBtn);
    itemBtns->addWidget(m_downBtn);
    itemBtns->addStretch();
    rightLay->addLayout(itemBtns);

    m_status = new QLabel(right);
    rightLay->addWidget(m_status);

    splitter->addWidget(right);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);
    outer->addWidget(splitter);

    connect(m_routineList, &QListWidget::itemSelectionChanged, this, &RoutinePage::onRoutineSelectionChanged);
    connect(m_newRoutineBtn, &QPushButton::clicked, this, &RoutinePage::onNewRoutine);
    connect(m_saveRoutineBtn, &QPushButton::clicked, this, &RoutinePage::onSaveRoutine);
    connect(m_deleteRoutineBtn, &QPushButton::clicked, this, &RoutinePage::onDeleteRoutine);
    connect(m_addItemBtn, &QPushButton::clicked, this, &RoutinePage::onAddItem);
    connect(m_editItemBtn, &QPushButton::clicked, this, &RoutinePage::onEditItem);
    connect(m_removeItemBtn, &QPushButton::clicked, this, &RoutinePage::onRemoveItem);
    connect(m_upBtn, &QPushButton::clicked, this, &RoutinePage::onMoveUp);
    connect(m_downBtn, &QPushButton::clicked, this, &RoutinePage::onMoveDown);
    connect(m_itemsTable, &QTableWidget::itemSelectionChanged, this, &RoutinePage::updateButtons);

    clearRoutineForm();
    updateButtons();
}

void RoutinePage::refresh() {
    loadRoutines();
    updateButtons();
}

void RoutinePage::enterNew() {
    loadRoutines();
    m_routineList->clearSelection();
    clearRoutineForm();
    m_nameEdit->setFocus();
    updateButtons();
}

void RoutinePage::enterExisting(int routineId) {
    loadRoutines();
    for (int i = 0; i < m_routineList->count(); ++i) {
        auto* it = m_routineList->item(i);
        if (it && it->data(Qt::UserRole).toInt() == routineId) {
            m_routineList->setCurrentItem(it);
            return;
        }
    }
    clearRoutineForm();
    updateButtons();
}

void RoutinePage::loadRoutines() {
    m_routineList->clear();
    const auto& s = Session::instance();
    if (!s.loggedIn()) return;
    const auto rs = RoutineService::listForUser(s.userId());
    for (const auto& r : rs) {
        const QString label = QStringLiteral("%1 [%2]%3")
                                  .arg(r.name, dayName(r.dayOfWeek),
                                       r.isActive ? QString() : tr(" (inactive)"));
        auto* it = new QListWidgetItem(label, m_routineList);
        it->setData(Qt::UserRole, r.id);
    }
}

void RoutinePage::clearRoutineForm() {
    m_currentRoutineId = 0;
    m_nameEdit->clear();
    m_dayCombo->setCurrentIndex(0);
    m_activeCheck->setChecked(true);
    m_itemsTable->setRowCount(0);
    m_status->clear();
}

void RoutinePage::applyRoutineToForm(int id) {
    Routine r;
    if (!RoutineService::getRoutine(id, &r)) return;
    m_currentRoutineId = r.id;
    m_nameEdit->setText(r.name);
    const int comboIdx = m_dayCombo->findData(r.dayOfWeek);
    m_dayCombo->setCurrentIndex(comboIdx >= 0 ? comboIdx : 0);
    m_activeCheck->setChecked(r.isActive);
    loadItems();
}

void RoutinePage::onRoutineSelectionChanged() {
    auto* it = m_routineList->currentItem();
    if (!it) return;
    const int id = it->data(Qt::UserRole).toInt();
    applyRoutineToForm(id);
    updateButtons();
}

void RoutinePage::onNewRoutine() {
    m_routineList->clearSelection();
    clearRoutineForm();
    m_nameEdit->setFocus();
    updateButtons();
}

void RoutinePage::onSaveRoutine() {
    m_status->clear();
    const auto& s = Session::instance();
    if (!s.loggedIn()) { m_status->setText(tr("Not logged in.")); return; }

    const QString name = m_nameEdit->text();
    const int dow = m_dayCombo->currentData().toInt();
    const bool active = m_activeCheck->isChecked();

    RoutineService::Result r;
    if (m_currentRoutineId > 0) {
        r = RoutineService::updateRoutine(m_currentRoutineId, name, dow, active);
    } else {
        r = RoutineService::createRoutine(s.userId(), name, dow, active);
    }
    if (!r.ok) { m_status->setText(tr("Save failed: %1").arg(r.error)); return; }
    m_currentRoutineId = r.id;
    m_status->setText(tr("Saved."));
    loadRoutines();
    // re-select the current id in the list
    for (int i = 0; i < m_routineList->count(); ++i) {
        auto* it = m_routineList->item(i);
        if (it->data(Qt::UserRole).toInt() == m_currentRoutineId) {
            m_routineList->setCurrentItem(it);
            break;
        }
    }
    updateButtons();
}

void RoutinePage::onDeleteRoutine() {
    if (m_currentRoutineId <= 0) return;
    const auto ret = QMessageBox::question(this, tr("Delete"),
                                           tr("Delete this routine and all its items?"),
                                           QMessageBox::Yes | QMessageBox::No,
                                           QMessageBox::No);
    if (ret != QMessageBox::Yes) return;
    const auto r = RoutineService::deleteRoutine(m_currentRoutineId);
    if (!r.ok) { m_status->setText(tr("Delete failed: %1").arg(r.error)); return; }
    clearRoutineForm();
    loadRoutines();
    updateButtons();
    m_status->setText(tr("Deleted."));
}

void RoutinePage::loadItems() {
    m_itemsTable->setRowCount(0);
    if (m_currentRoutineId <= 0) return;
    const auto items = RoutineService::listItems(m_currentRoutineId);
    m_itemsTable->setRowCount(items.size());
    for (int i = 0; i < items.size(); ++i) {
        const auto& it = items[i];
        Exercise e;
        ExerciseService::findById(it.exerciseId, &e);
        auto* posItem = new QTableWidgetItem(QString::number(it.position));
        posItem->setData(Qt::UserRole, it.id);
        m_itemsTable->setItem(i, 0, posItem);
        m_itemsTable->setItem(i, 1, new QTableWidgetItem(e.name));
        m_itemsTable->setItem(i, 2, new QTableWidgetItem(QString::number(it.targetSets)));
        m_itemsTable->setItem(i, 3, new QTableWidgetItem(QString::number(it.targetReps)));
        m_itemsTable->setItem(i, 4, new QTableWidgetItem(QString::number(it.targetWeightKg, 'f', 1)));
    }
}

int RoutinePage::currentItemId() const {
    const int row = m_itemsTable->currentRow();
    if (row < 0) return 0;
    auto* it = m_itemsTable->item(row, 0);
    return it ? it->data(Qt::UserRole).toInt() : 0;
}

void RoutinePage::updateButtons() {
    const bool hasRoutine = m_currentRoutineId > 0;
    m_deleteRoutineBtn->setEnabled(hasRoutine);
    m_addItemBtn->setEnabled(hasRoutine);
    const bool hasItem = hasRoutine && currentItemId() > 0;
    m_editItemBtn->setEnabled(hasItem);
    m_removeItemBtn->setEnabled(hasItem);
    m_upBtn->setEnabled(hasItem);
    m_downBtn->setEnabled(hasItem);
}

void RoutinePage::onAddItem() {
    if (m_currentRoutineId <= 0) {
        m_status->setText(tr("Save the routine first.")); return;
    }
    ExercisePickerDialog picker(this);
    if (picker.exec() != QDialog::Accepted) return;
    const int exerciseId = picker.selectedExerciseId();
    if (exerciseId <= 0) return;

    Exercise e;
    ExerciseService::findById(exerciseId, &e);

    RoutineItemDialog dlg(this);
    dlg.setExerciseName(e.name);
    dlg.setValues(3, 10, 0.0);
    if (dlg.exec() != QDialog::Accepted) return;

    const auto r = RoutineService::addItem(m_currentRoutineId, exerciseId,
                                           dlg.sets(), dlg.reps(), dlg.weightKg());
    if (!r.ok) { m_status->setText(tr("Add item failed: %1").arg(r.error)); return; }
    loadItems();
    updateButtons();
}

void RoutinePage::onEditItem() {
    const int itemId = currentItemId();
    if (itemId <= 0) return;
    const auto items = RoutineService::listItems(m_currentRoutineId);
    const auto it = std::find_if(items.begin(), items.end(),
                                 [&](const RoutineItem& x) { return x.id == itemId; });
    if (it == items.end()) return;
    Exercise e;
    ExerciseService::findById(it->exerciseId, &e);

    RoutineItemDialog dlg(this);
    dlg.setExerciseName(e.name);
    dlg.setValues(it->targetSets, it->targetReps, it->targetWeightKg);
    if (dlg.exec() != QDialog::Accepted) return;
    const auto r = RoutineService::updateItem(itemId, dlg.sets(), dlg.reps(), dlg.weightKg());
    if (!r.ok) { m_status->setText(tr("Update item failed: %1").arg(r.error)); return; }
    loadItems();
}

void RoutinePage::onRemoveItem() {
    const int itemId = currentItemId();
    if (itemId <= 0) return;
    const auto ret = QMessageBox::question(this, tr("Remove"),
                                           tr("Remove this item?"),
                                           QMessageBox::Yes | QMessageBox::No,
                                           QMessageBox::No);
    if (ret != QMessageBox::Yes) return;
    const auto r = RoutineService::removeItem(itemId);
    if (!r.ok) { m_status->setText(tr("Remove failed: %1").arg(r.error)); return; }
    loadItems();
    updateButtons();
}

void RoutinePage::onMoveUp() {
    const int itemId = currentItemId();
    if (itemId <= 0) return;
    const auto r = RoutineService::moveItemUp(itemId);
    if (!r.ok) { m_status->setText(r.error); return; }
    loadItems();
    // re-select same id
    for (int i = 0; i < m_itemsTable->rowCount(); ++i) {
        auto* it = m_itemsTable->item(i, 0);
        if (it && it->data(Qt::UserRole).toInt() == itemId) {
            m_itemsTable->selectRow(i);
            break;
        }
    }
}

void RoutinePage::onMoveDown() {
    const int itemId = currentItemId();
    if (itemId <= 0) return;
    const auto r = RoutineService::moveItemDown(itemId);
    if (!r.ok) { m_status->setText(r.error); return; }
    loadItems();
    for (int i = 0; i < m_itemsTable->rowCount(); ++i) {
        auto* it = m_itemsTable->item(i, 0);
        if (it && it->data(Qt::UserRole).toInt() == itemId) {
            m_itemsTable->selectRow(i);
            break;
        }
    }
}
