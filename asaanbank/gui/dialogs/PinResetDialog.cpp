#include "PinResetDialog.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QMessageBox>

PinResetDialog::PinResetDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("Reset PIN / Clear Lockout");
    setMinimumWidth(320);

    pinEdit = new QLineEdit(this);
    pinEdit->setEchoMode(QLineEdit::Password);
    pinEdit->setPlaceholderText("New 4-digit PIN");

    auto* form = new QFormLayout();
    form->addRow("New PIN:", pinEdit);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &PinResetDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void PinResetDialog::onAccept() {
    if (pinEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Missing PIN", "Enter a new PIN.");
        return;
    }
    pin = pinEdit->text();
    accept();
}

bool PinResetDialog::getNewPin(QWidget* parent, QString& outPin) {
    PinResetDialog dlg(parent);
    if (dlg.exec() != QDialog::Accepted) return false;
    outPin = dlg.pin;
    return true;
}
