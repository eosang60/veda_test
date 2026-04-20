#include "pages/signuppage.h"

#include "services/authservice.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

SignupPage::SignupPage(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);
    outer->addWidget(new QLabel(tr("Sign up"), this));

    auto* form = new QFormLayout();
    m_loginId = new QLineEdit(this);
    m_password = new QLineEdit(this);
    m_password->setEchoMode(QLineEdit::Password);
    m_name = new QLineEdit(this);
    m_height = new QDoubleSpinBox(this);
    m_height->setRange(50.0, 260.0);
    m_height->setDecimals(1);
    m_height->setSuffix(tr(" cm"));
    m_height->setValue(170.0);

    form->addRow(tr("Login ID"), m_loginId);
    form->addRow(tr("Password"), m_password);
    form->addRow(tr("Name"), m_name);
    form->addRow(tr("Height"), m_height);
    outer->addLayout(form);

    auto* buttons = new QHBoxLayout();
    auto* signupBtn = new QPushButton(tr("Sign up"), this);
    auto* backBtn = new QPushButton(tr("Back to Login"), this);
    buttons->addWidget(signupBtn);
    buttons->addWidget(backBtn);
    outer->addLayout(buttons);

    m_status = new QLabel(this);
    outer->addWidget(m_status);
    outer->addStretch();

    connect(signupBtn, &QPushButton::clicked, this, &SignupPage::onSubmit);
    connect(backBtn, &QPushButton::clicked, this, &SignupPage::backRequested);
}

void SignupPage::onSubmit() {
    m_status->clear();
    const auto r = AuthService::signUp(
        m_loginId->text(), m_password->text(), m_name->text(), m_height->value());
    if (!r.ok) {
        m_status->setText(tr("Sign up failed: %1").arg(r.error));
        return;
    }
    m_loginId->clear();
    m_password->clear();
    m_name->clear();
    m_height->setValue(170.0);
    m_status->setText(tr("Sign up successful. Please log in."));
    emit signupSucceeded();
}
