#include "dialogs/routineitemdialog.h"

#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>

RoutineItemDialog::RoutineItemDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(tr("Routine item"));
    auto* outer = new QVBoxLayout(this);

    auto* form = new QFormLayout();
    m_name = new QLabel(this);
    m_sets = new QSpinBox(this);
    m_sets->setRange(0, 100);
    m_sets->setValue(3);
    m_reps = new QSpinBox(this);
    m_reps->setRange(0, 1000);
    m_reps->setValue(10);
    m_weight = new QDoubleSpinBox(this);
    m_weight->setRange(0.0, 1000.0);
    m_weight->setDecimals(1);
    m_weight->setSingleStep(2.5);
    form->addRow(tr("Exercise"), m_name);
    form->addRow(tr("Sets"), m_sets);
    form->addRow(tr("Reps"), m_reps);
    form->addRow(tr("Weight (kg)"), m_weight);
    outer->addLayout(form);

    auto* bb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    outer->addWidget(bb);
    connect(bb, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void RoutineItemDialog::setExerciseName(const QString& name) { m_name->setText(name); }
void RoutineItemDialog::setValues(int sets, int reps, double weightKg) {
    m_sets->setValue(sets);
    m_reps->setValue(reps);
    m_weight->setValue(weightKg);
}
int RoutineItemDialog::sets() const { return m_sets->value(); }
int RoutineItemDialog::reps() const { return m_reps->value(); }
double RoutineItemDialog::weightKg() const { return m_weight->value(); }
