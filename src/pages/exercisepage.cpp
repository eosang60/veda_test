#include "pages/exercisepage.h"

#include "services/exerciseservice.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QTableWidget>
#include <QTextEdit>
#include <QVBoxLayout>

ExercisePage::ExercisePage(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);

    auto* header = new QHBoxLayout();
    header->addWidget(new QLabel(tr("Exercise library"), this));
    auto* backBtn = new QPushButton(tr("Back"), this);
    header->addStretch();
    header->addWidget(backBtn);
    outer->addLayout(header);
    connect(backBtn, &QPushButton::clicked, this, &ExercisePage::backRequested);

    auto* splitter = new QSplitter(this);

    // left side
    auto* left = new QWidget(splitter);
    auto* leftLay = new QVBoxLayout(left);
    auto* searchRow = new QHBoxLayout();
    m_searchEdit = new QLineEdit(left);
    m_searchEdit->setPlaceholderText(tr("Search by name"));
    m_searchBtn = new QPushButton(tr("Search"), left);
    searchRow->addWidget(m_searchEdit);
    searchRow->addWidget(m_searchBtn);
    leftLay->addLayout(searchRow);

    m_table = new QTableWidget(left);
    m_table->setColumnCount(3);
    m_table->setHorizontalHeaderLabels({tr("Name"), tr("MET"), tr("Short description")});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    leftLay->addWidget(m_table);

    m_emptyLabel = new QLabel(left);
    m_addFromEmptyBtn = new QPushButton(tr("Add new exercise"), left);
    m_addFromEmptyBtn->setVisible(false);
    leftLay->addWidget(m_emptyLabel);
    leftLay->addWidget(m_addFromEmptyBtn);

    splitter->addWidget(left);

    // right side
    auto* right = new QWidget(splitter);
    auto* rightLay = new QVBoxLayout(right);
    auto* form = new QFormLayout();
    m_nameEdit = new QLineEdit(right);
    m_shortDescEdit = new QLineEdit(right);
    m_howToEdit = new QTextEdit(right);
    m_howToEdit->setAcceptRichText(false);
    m_metEdit = new QDoubleSpinBox(right);
    m_metEdit->setRange(0.0, 24.9);
    m_metEdit->setDecimals(1);
    m_metEdit->setSingleStep(0.5);
    m_metEdit->setValue(4.0);
    form->addRow(tr("Name"), m_nameEdit);
    form->addRow(tr("Short description"), m_shortDescEdit);
    form->addRow(tr("How to"), m_howToEdit);
    form->addRow(tr("MET"), m_metEdit);
    rightLay->addLayout(form);

    auto* buttons = new QHBoxLayout();
    m_newBtn = new QPushButton(tr("New"), right);
    m_saveBtn = new QPushButton(tr("Save"), right);
    m_deleteBtn = new QPushButton(tr("Delete"), right);
    buttons->addWidget(m_newBtn);
    buttons->addWidget(m_saveBtn);
    buttons->addWidget(m_deleteBtn);
    buttons->addStretch();
    rightLay->addLayout(buttons);

    m_status = new QLabel(right);
    rightLay->addWidget(m_status);
    rightLay->addStretch();

    splitter->addWidget(right);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);
    outer->addWidget(splitter);

    connect(m_searchBtn, &QPushButton::clicked, this, &ExercisePage::onSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &ExercisePage::onSearch);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &ExercisePage::onTableSelection);
    connect(m_addFromEmptyBtn, &QPushButton::clicked, this, &ExercisePage::onAddNewFromEmpty);
    connect(m_newBtn, &QPushButton::clicked, this, &ExercisePage::onNew);
    connect(m_saveBtn, &QPushButton::clicked, this, &ExercisePage::onSave);
    connect(m_deleteBtn, &QPushButton::clicked, this, &ExercisePage::onDelete);

    clearForm();
    updateButtons();
}

void ExercisePage::refresh() {
    doSearch(m_searchEdit->text());
}

void ExercisePage::onSearch() {
    doSearch(m_searchEdit->text());
}

void ExercisePage::doSearch(const QString& query) {
    const auto items = query.trimmed().isEmpty()
                           ? ExerciseService::listAll()
                           : ExerciseService::search(query);
    fillTable(items, query.trimmed());
}

void ExercisePage::fillTable(const QVector<Exercise>& items, const QString& query) {
    m_table->clearSelection();
    m_table->setRowCount(items.size());
    for (int i = 0; i < items.size(); ++i) {
        const auto& e = items[i];
        auto* nameItem = new QTableWidgetItem(e.name);
        nameItem->setData(Qt::UserRole, e.id);
        m_table->setItem(i, 0, nameItem);
        m_table->setItem(i, 1, new QTableWidgetItem(QString::number(e.met, 'f', 1)));
        m_table->setItem(i, 2, new QTableWidgetItem(e.shortDesc));
    }
    const bool empty = items.isEmpty();
    m_addFromEmptyBtn->setVisible(empty);
    if (empty) {
        m_emptyLabel->setText(query.isEmpty()
                                  ? tr("No exercises yet.")
                                  : tr("No match for \"%1\".").arg(query));
    } else {
        m_emptyLabel->clear();
    }
}

void ExercisePage::onTableSelection() {
    const int row = m_table->currentRow();
    if (row < 0) return;
    loadFormFromRow(row);
    updateButtons();
}

void ExercisePage::loadFormFromRow(int row) {
    auto* it = m_table->item(row, 0);
    if (!it) return;
    const int id = it->data(Qt::UserRole).toInt();
    Exercise e;
    if (!ExerciseService::findById(id, &e)) return;
    m_currentId = e.id;
    m_nameEdit->setText(e.name);
    m_shortDescEdit->setText(e.shortDesc);
    m_howToEdit->setPlainText(e.howTo);
    m_metEdit->setValue(e.met);
}

void ExercisePage::clearForm() {
    m_currentId = 0;
    m_nameEdit->clear();
    m_shortDescEdit->clear();
    m_howToEdit->clear();
    m_metEdit->setValue(4.0);
    m_status->clear();
}

void ExercisePage::updateButtons() {
    m_deleteBtn->setEnabled(m_currentId > 0);
}

void ExercisePage::onNew() {
    m_table->clearSelection();
    clearForm();
    m_nameEdit->setFocus();
    updateButtons();
}

void ExercisePage::onSave() {
    m_status->clear();
    ExerciseService::Result r;
    if (m_currentId > 0) {
        r = ExerciseService::update(m_currentId,
                                    m_nameEdit->text(),
                                    m_shortDescEdit->text(),
                                    m_howToEdit->toPlainText(),
                                    m_metEdit->value());
    } else {
        r = ExerciseService::create(m_nameEdit->text(),
                                    m_shortDescEdit->text(),
                                    m_howToEdit->toPlainText(),
                                    m_metEdit->value());
    }
    if (!r.ok) {
        m_status->setText(tr("Save failed: %1").arg(r.error));
        return;
    }
    m_currentId = r.id;
    m_status->setText(tr("Saved."));
    doSearch(m_searchEdit->text());
    updateButtons();
}

void ExercisePage::onDelete() {
    if (m_currentId <= 0) return;
    const auto ret = QMessageBox::question(this, tr("Delete"),
                                           tr("Delete this exercise?"),
                                           QMessageBox::Yes | QMessageBox::No,
                                           QMessageBox::No);
    if (ret != QMessageBox::Yes) return;
    const auto r = ExerciseService::remove(m_currentId);
    if (!r.ok) {
        m_status->setText(tr("Delete failed: %1").arg(r.error));
        return;
    }
    clearForm();
    doSearch(m_searchEdit->text());
    updateButtons();
    m_status->setText(tr("Deleted."));
}

void ExercisePage::onAddNewFromEmpty() {
    clearForm();
    m_nameEdit->setText(m_searchEdit->text().trimmed());
    m_nameEdit->setFocus();
}
