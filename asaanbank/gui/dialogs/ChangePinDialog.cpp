#include "ChangePinDialog.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QMessageBox>

ChangePinDialog::ChangePinDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("Change PIN");
    setMinimumWidth(320);

    currentEdit = new QLineEdit(this);
    currentEdit->setEchoMode(QLineEdit::Password);
    newEdit = new QLineEdit(this);
    newEdit->setEchoMode(QLineEdit::Password);
    confirmEdit = new QLineEdit(this);
    confirmEdit->setEchoMode(QLineEdit::Password);

    auto* form = new QFormLayout();
    form->addRow("Current PIN:", currentEdit);
    form->addRow("New PIN:", newEdit);
    form->addRow("Confirm new PIN:", confirmEdit);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &ChangePinDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void ChangePinDialog::onAccept() {
    if (currentEdit->text().isEmpty() || newEdit->text().isEmpty() || confirmEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Missing fields", "Fill in all three PIN fields.");
        return;
    }
    currentPin = currentEdit->text();
    newPin = newEdit->text();
    confirmPin = confirmEdit->text();
    accept();
}

bool ChangePinDialog::getPins(QWidget* parent, QString& outCurrent, QString& outNewPin, QString& outConfirm) {
    ChangePinDialog dlg(parent);
    if (dlg.exec() != QDialog::Accepted) return false;
    outCurrent = dlg.currentPin;
    outNewPin = dlg.newPin;
    outConfirm = dlg.confirmPin;
    return true;
}
