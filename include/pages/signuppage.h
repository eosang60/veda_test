#pragma once

#include <QWidget>

class QLineEdit;
class QDoubleSpinBox;
class QLabel;

class SignupPage : public QWidget {
    Q_OBJECT
public:
    explicit SignupPage(QWidget* parent = nullptr);

signals:
    void signupSucceeded();
    void backRequested();

private slots:
    void onSubmit();

private:
    QLineEdit* m_loginId = nullptr;
    QLineEdit* m_password = nullptr;
    QLineEdit* m_name = nullptr;
    QDoubleSpinBox* m_height = nullptr;
    QLabel* m_status = nullptr;
};
