#include "pages/loginpage.h"

#include "services/authservice.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginPage::LoginPage(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);
    outer->addWidget(new QLabel(tr("Login"), this));

    auto* form = new QFormLayout();
    m_loginId = new QLineEdit(this);
    m_password = new QLineEdit(this);
    m_password->setEchoMode(QLineEdit::Password);
    form->addRow(tr("Login ID"), m_loginId);
    form->addRow(tr("Password"), m_password);
    outer->addLayout(form);

    auto* buttons = new QHBoxLayout();
    auto* loginBtn = new QPushButton(tr("Login"), this);
    auto* signupBtn = new QPushButton(tr("Go to Sign up"), this);
    buttons->addWidget(loginBtn);
    buttons->addWidget(signupBtn);
    outer->addLayout(buttons);

    m_status = new QLabel(this);
    outer->addWidget(m_status);
    outer->addStretch();

    connect(loginBtn, &QPushButton::clicked, this, &LoginPage::onSubmit);
    connect(m_password, &QLineEdit::returnPressed, this, &LoginPage::onSubmit);
    connect(signupBtn, &QPushButton::clicked, this, &LoginPage::signupRequested);
}

void LoginPage::onSubmit() {
    m_status->clear();
    const auto result = AuthService::login(m_loginId->text(), m_password->text());
    if (!result.ok) {
        m_status->setText(tr("Login failed: %1").arg(result.error));
        return;
    }
    m_password->clear();
    emit loginSucceeded(result.userId, result.loginId, result.name);
}
