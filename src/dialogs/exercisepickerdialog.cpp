#include "dialogs/exercisepickerdialog.h"

#include "dialogs/exerciseeditdialog.h"
#include "services/exerciseservice.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

ExercisePickerDialog::ExercisePickerDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(tr("Pick exercise"));
    resize(560, 420);
    auto* outer = new QVBoxLayout(this);

    auto* searchRow = new QHBoxLayout();
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(tr("Search by name"));
    auto* searchBtn = new QPushButton(tr("Search"), this);
    searchRow->addWidget(m_searchEdit);
    searchRow->addWidget(searchBtn);
    outer->addLayout(searchRow);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(3);
    m_table->setHorizontalHeaderLabels({tr("Name"), tr("MET"), tr("Short description")});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    outer->addWidget(m_table);

    m_empty = new QLabel(this);
    outer->addWidget(m_empty);

    m_addNewBtn = new QPushButton(tr("Add new exercise"), this);
    outer->addWidget(m_addNewBtn);

    auto* bb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    m_okBtn = bb->button(QDialogButtonBox::Ok);
    outer->addWidget(bb);

    connect(searchBtn, &QPushButton::clicked, this, &ExercisePickerDialog::onSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &ExercisePickerDialog::onSearch);
    connect(m_addNewBtn, &QPushButton::clicked, this, &ExercisePickerDialog::onAddNew);
    connect(bb, &QDialogButtonBox::accepted, this, &ExercisePickerDialog::onAccept);
    connect(bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_table, &QTableWidget::itemDoubleClicked, this, &ExercisePickerDialog::onRowActivated);

    refresh(QString());
}

void ExercisePickerDialog::refresh(const QString& query) {
    const auto items = query.isEmpty()
                           ? ExerciseService::listAll()
                           : ExerciseService::search(query);
    m_table->setRowCount(items.size());
    for (int i = 0; i < items.size(); ++i) {
        const auto& e = items[i];
        auto* nameItem = new QTableWidgetItem(e.name);
        nameItem->setData(Qt::UserRole, e.id);
        m_table->setItem(i, 0, nameItem);
        m_table->setItem(i, 1, new QTableWidgetItem(QString::number(e.met, 'f', 1)));
        m_table->setItem(i, 2, new QTableWidgetItem(e.shortDesc));
    }
    if (items.isEmpty()) {
        m_empty->setText(query.isEmpty()
                             ? tr("No exercises yet. Use \"Add new exercise\".")
                             : tr("No match for \"%1\". Use \"Add new exercise\".").arg(query));
    } else {
        m_empty->clear();
    }
}

void ExercisePickerDialog::onSearch() {
    refresh(m_searchEdit->text());
}

void ExercisePickerDialog::onAddNew() {
    ExerciseEditDialog dlg(this);
    Exercise e;
    e.name = m_searchEdit->text().trimmed();
    dlg.setExercise(e);
    if (dlg.exec() == QDialog::Accepted) {
        refresh(m_searchEdit->text());
    }
}

void ExercisePickerDialog::onAccept() {
    const int row = m_table->currentRow();
    if (row < 0) return;
    auto* item = m_table->item(row, 0);
    if (!item) return;
    m_selectedId = item->data(Qt::UserRole).toInt();
    accept();
}

void ExercisePickerDialog::onRowActivated() {
    onAccept();
}
