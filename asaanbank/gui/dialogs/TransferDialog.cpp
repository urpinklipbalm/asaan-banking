#include "TransferDialog.h"
#include "../Categories.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QMessageBox>

TransferDialog::TransferDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("Transfer Funds");
    setMinimumWidth(360);

    destEdit = new QLineEdit(this);
    destEdit->setPlaceholderText("e.g. 100001");
    amountEdit = new QLineEdit(this);
    amountEdit->setPlaceholderText("e.g. 500.00");

    categoryCombo = new QComboBox(this);
    categoryCombo->setEditable(true);
    categoryCombo->addItems(Categories::standard());
    categoryCombo->setCurrentText("general");
    categoryCombo->lineEdit()->setPlaceholderText("pick a category or type your own");

    auto* form = new QFormLayout();
    form->addRow("Destination account number:", destEdit);
    form->addRow("Amount:", amountEdit);
    form->addRow("Category (optional):", categoryCombo);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &TransferDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void TransferDialog::onAccept() {
    bool destOk = false;
    long dest = destEdit->text().trimmed().toLong(&destOk);
    if (!destOk || dest <= 0) {
        QMessageBox::warning(this, "Invalid account", "Enter a valid destination account number.");
        return;
    }
    bool amountOk = false;
    double value = amountEdit->text().trimmed().toDouble(&amountOk);
    if (!amountOk || value <= 0.0) {
        QMessageBox::warning(this, "Invalid amount", "Enter a valid amount greater than 0.");
        return;
    }
    destAccount = dest;
    amount = value;
    category = categoryCombo->currentText().trimmed();
    accept();
}

bool TransferDialog::getTransferDetails(QWidget* parent, long& outDestAccount,
                                         double& outAmount, QString& outCategory) {
    TransferDialog dlg(parent);
    if (dlg.exec() != QDialog::Accepted) return false;
    outDestAccount = dlg.destAccount;
    outAmount = dlg.amount;
    outCategory = dlg.category;
    return true;
}
