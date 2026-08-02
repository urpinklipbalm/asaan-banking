#include "StatusDialog.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>

StatusDialog::StatusDialog(AccountStatus current, QWidget* parent) : QDialog(parent) {
    setWindowTitle("Change Account Status");
    setMinimumWidth(300);

    statusCombo = new QComboBox(this);
    statusCombo->addItems({"Active", "Blocked", "Closed"});
    int index = current == AccountStatus::BLOCKED ? 1 : current == AccountStatus::CLOSED ? 2 : 0;
    statusCombo->setCurrentIndex(index);

    auto* form = new QFormLayout();
    form->addRow("New status:", statusCombo);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

bool StatusDialog::getNewStatus(QWidget* parent, AccountStatus current, AccountStatus& outStatus) {
    StatusDialog dlg(current, parent);
    if (dlg.exec() != QDialog::Accepted) return false;
    int idx = dlg.statusCombo->currentIndex();
    outStatus = idx == 1 ? AccountStatus::BLOCKED : idx == 2 ? AccountStatus::CLOSED : AccountStatus::ACTIVE;
    return true;
}
