#include "OpenAccountDialog.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QMessageBox>

OpenAccountDialog::OpenAccountDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("Open New Account");
    setMinimumWidth(380);

    nameEdit = new QLineEdit(this);
    nameEdit->setPlaceholderText("Full name");
    phoneEdit = new QLineEdit(this);
    phoneEdit->setPlaceholderText("e.g. 03001234567");
    addressEdit = new QLineEdit(this);
    addressEdit->setPlaceholderText("Address");
    typeCombo = new QComboBox(this);
    typeCombo->addItems({"savings", "current"});
    balanceEdit = new QLineEdit(this);
    balanceEdit->setPlaceholderText("Opening balance, e.g. 5000");
    pinEdit = new QLineEdit(this);
    pinEdit->setEchoMode(QLineEdit::Password);
    pinEdit->setPlaceholderText("4-digit PIN");

    auto* form = new QFormLayout();
    form->addRow("Customer name:", nameEdit);
    form->addRow("Phone number:", phoneEdit);
    form->addRow("Address:", addressEdit);
    form->addRow("Account type:", typeCombo);
    form->addRow("Opening balance:", balanceEdit);
    form->addRow("Initial PIN:", pinEdit);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &OpenAccountDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void OpenAccountDialog::onAccept() {
    if (nameEdit->text().trimmed().isEmpty() || phoneEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Missing fields", "Name and phone number are required.");
        return;
    }
    bool ok = false;
    double balance = balanceEdit->text().trimmed().toDouble(&ok);
    if (!ok || balance < 0.0) {
        QMessageBox::warning(this, "Invalid balance", "Enter a valid opening balance (0 or more).");
        return;
    }
    if (pinEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Missing PIN", "Set an initial PIN for this account.");
        return;
    }

    result.name = nameEdit->text().trimmed();
    result.phone = phoneEdit->text().trimmed();
    result.address = addressEdit->text().trimmed();
    result.type = typeCombo->currentText();
    result.openingBalance = balance;
    result.pin = pinEdit->text();
    accept();
}

bool OpenAccountDialog::getNewAccountDetails(QWidget* parent, NewAccountInput& out) {
    OpenAccountDialog dlg(parent);
    if (dlg.exec() != QDialog::Accepted) return false;
    out = dlg.result;
    return true;
}
