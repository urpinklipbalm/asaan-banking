#include "AtmLoginPage.h"
#include "theme.h"
#include "bankservice.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFrame>
#include <QPushButton>

AtmLoginPage::AtmLoginPage(std::vector<Account>& accountsRef, QWidget* parent)
    : QWidget(parent), accounts(accountsRef) {
    auto* outer = new QVBoxLayout(this);
    outer->addStretch(1);

    auto* card = new QFrame(this);
    card->setObjectName("Card");
    Theme::applyCardShadow(card);
    card->setFixedWidth(380);
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(28, 28, 28, 28);
    cardLayout->setSpacing(14);

    auto* title = new QLabel("ATM Login");
    title->setObjectName("SectionLabel");

    accountNumberEdit = new QLineEdit(card);
    accountNumberEdit->setPlaceholderText("Account number, e.g. 100000");
    pinEdit = new QLineEdit(card);
    pinEdit->setEchoMode(QLineEdit::Password);
    pinEdit->setPlaceholderText("PIN");
    pinEdit->setMaxLength(4);

    auto* form = new QFormLayout();
    form->addRow("Account number:", accountNumberEdit);
    form->addRow("PIN:", pinEdit);

    errorLabel = new QLabel("");
    errorLabel->setObjectName("ErrorLabel");
    errorLabel->setWordWrap(true);

    auto* loginButton = new QPushButton("Login");
    auto* backButton = new QPushButton("Back");
    backButton->setObjectName("SecondaryButton");

    auto* buttonRow = new QHBoxLayout();
    buttonRow->addWidget(backButton);
    buttonRow->addStretch(1);
    buttonRow->addWidget(loginButton);

    cardLayout->addWidget(title);
    cardLayout->addLayout(form);
    cardLayout->addWidget(errorLabel);
    cardLayout->addLayout(buttonRow);

    auto* centerRow = new QHBoxLayout();
    centerRow->addStretch(1);
    centerRow->addWidget(card);
    centerRow->addStretch(1);
    outer->addLayout(centerRow);
    outer->addStretch(2);

    connect(loginButton, &QPushButton::clicked, this, &AtmLoginPage::attemptLogin);
    connect(backButton, &QPushButton::clicked, this, &AtmLoginPage::backRequested);
    connect(pinEdit, &QLineEdit::returnPressed, this, &AtmLoginPage::attemptLogin);
}

void AtmLoginPage::resetForm() {
    accountNumberEdit->clear();
    pinEdit->clear();
    errorLabel->clear();
    accountNumberEdit->setFocus();
}

void AtmLoginPage::attemptLogin() {
    bool ok = false;
    long accNum = accountNumberEdit->text().trimmed().toLong(&ok);
    if (!ok || accNum <= 0) {
        errorLabel->setText("Enter a valid account number.");
        return;
    }

    BankService::LoginResult result = BankService::attemptLogin(accounts, accNum, pinEdit->text().toStdString());
    if (result.success) {
        emit loginSucceeded(result.accountIndex);
        return;
    }

    errorLabel->setText(QString::fromStdString(result.message));
    pinEdit->clear();
    pinEdit->setFocus();
}
