#include "dialogs/exerciseeditdialog.h"

#include "services/exerciseservice.h"

#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>

ExerciseEditDialog::ExerciseEditDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(tr("Exercise"));
    auto* outer = new QVBoxLayout(this);

    auto* form = new QFormLayout();
    m_name = new QLineEdit(this);
    m_shortDesc = new QLineEdit(this);
    m_howTo = new QTextEdit(this);
    m_howTo->setAcceptRichText(false);
    m_met = new QDoubleSpinBox(this);
    m_met->setRange(0.0, 24.9);
    m_met->setDecimals(1);
    m_met->setSingleStep(0.5);
    m_met->setValue(4.0);
    form->addRow(tr("Name"), m_name);
    form->addRow(tr("Short description"), m_shortDesc);
    form->addRow(tr("How to"), m_howTo);
    form->addRow(tr("MET"), m_met);
    outer->addLayout(form);

    m_status = new QLabel(this);
    outer->addWidget(m_status);

    auto* bb = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    outer->addWidget(bb);
    connect(bb, &QDialogButtonBox::accepted, this, &ExerciseEditDialog::onSave);
    connect(bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void ExerciseEditDialog::setExercise(const Exercise& e) {
    m_editingId = e.id;
    m_name->setText(e.name);
    m_shortDesc->setText(e.shortDesc);
    m_howTo->setPlainText(e.howTo);
    if (e.met > 0.0) m_met->setValue(e.met);
    setWindowTitle(e.id > 0 ? tr("Edit exercise") : tr("New exercise"));
}

Exercise ExerciseEditDialog::exercise() const {
    Exercise e;
    e.id = m_editingId;
    e.name = m_name->text();
    e.shortDesc = m_shortDesc->text();
    e.howTo = m_howTo->toPlainText();
    e.met = m_met->value();
    return e;
}

void ExerciseEditDialog::onSave() {
    m_status->clear();
    const auto e = exercise();
    ExerciseService::Result r;
    if (m_editingId > 0) {
        r = ExerciseService::update(m_editingId, e.name, e.shortDesc, e.howTo, e.met);
    } else {
        r = ExerciseService::create(e.name, e.shortDesc, e.howTo, e.met);
    }
    if (!r.ok) {
        m_status->setText(tr("Save failed: %1").arg(r.error));
        return;
    }
    m_resultId = r.id;
    accept();
}
