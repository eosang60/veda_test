#include "dialogs/selectroutinedialog.h"

#include "models/routine.h"
#include "services/routineservice.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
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
    default: return QObject::tr("Any");
    }
}
}

SelectRoutineDialog::SelectRoutineDialog(int userId, QWidget* parent)
    : QDialog(parent), m_userId(userId) {
    setWindowTitle(tr("Select routine for today"));
    resize(420, 320);

    auto* outer = new QVBoxLayout(this);
    outer->addWidget(new QLabel(tr("Choose a routine to assign to today:"), this));

    m_list = new QListWidget(this);
    outer->addWidget(m_list);

    auto* btnRow = new QHBoxLayout();
    m_okBtn = new QPushButton(tr("OK"), this);
    auto* cancelBtn = new QPushButton(tr("Cancel"), this);
    btnRow->addStretch();
    btnRow->addWidget(m_okBtn);
    btnRow->addWidget(cancelBtn);
    outer->addLayout(btnRow);

    m_okBtn->setEnabled(false);

    connect(m_okBtn, &QPushButton::clicked, this, &SelectRoutineDialog::onAccept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_list, &QListWidget::itemSelectionChanged,
            this, &SelectRoutineDialog::onSelectionChanged);
    connect(m_list, &QListWidget::itemDoubleClicked,
            this, [this](QListWidgetItem*) { onAccept(); });

    loadRoutines();
}

void SelectRoutineDialog::loadRoutines() {
    m_list->clear();
    const auto rs = RoutineService::listForUser(m_userId);
    for (const auto& r : rs) {
        if (!r.isActive) continue;
        const QString label = QStringLiteral("%1 [%2]").arg(r.name, dayText(r.dayOfWeek));
        auto* it = new QListWidgetItem(label, m_list);
        it->setData(Qt::UserRole, r.id);
    }
    if (m_list->count() == 0) {
        auto* hint = new QListWidgetItem(tr("(no active routines — add one first)"), m_list);
        hint->setFlags(Qt::NoItemFlags);
    }
}

void SelectRoutineDialog::onSelectionChanged() {
    auto* it = m_list->currentItem();
    m_okBtn->setEnabled(it && (it->flags() & Qt::ItemIsSelectable));
}

void SelectRoutineDialog::onAccept() {
    auto* it = m_list->currentItem();
    if (!it || !(it->flags() & Qt::ItemIsSelectable)) return;
    m_selectedRoutineId = it->data(Qt::UserRole).toInt();
    accept();
}
