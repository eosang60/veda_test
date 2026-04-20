#pragma once

#include <QWidget>

class QLineEdit;
class QLabel;

class LoginPage : public QWidget {
    Q_OBJECT
public:
    explicit LoginPage(QWidget* parent = nullptr);

signals:
    void loginSucceeded(int userId, const QString& loginId, const QString& name);
    void signupRequested();

private slots:
    void onSubmit();

private:
    QLineEdit* m_loginId = nullptr;
    QLineEdit* m_password = nullptr;
    QLabel* m_status = nullptr;
};
