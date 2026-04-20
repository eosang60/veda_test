#pragma once

#include <QDialog>
#include <QString>

class QLabel;
class QSpinBox;
class QDoubleSpinBox;

class RoutineItemDialog : public QDialog {
    Q_OBJECT
public:
    explicit RoutineItemDialog(QWidget* parent = nullptr);

    void setExerciseName(const QString& name);
    void setValues(int sets, int reps, double weightKg);

    int sets() const;
    int reps() const;
    double weightKg() const;

private:
    QLabel* m_name = nullptr;
    QSpinBox* m_sets = nullptr;
    QSpinBox* m_reps = nullptr;
    QDoubleSpinBox* m_weight = nullptr;
};
