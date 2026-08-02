#include "EditAccountDialog.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>

EditAccountDialog::EditAccountDialog(const QString& currentName, const QString& currentPhone,
                                      const QString& currentAddress, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle("Edit Account Details");
    setMinimumWidth(360);

    nameEdit = new QLineEdit(currentName, this);
    phoneEdit = new QLineEdit(currentPhone, this);
    addressEdit = new QLineEdit(currentAddress, this);

    auto* form = new QFormLayout();
    form->addRow("Name:", nameEdit);
    form->addRow("Phone:", phoneEdit);
    form->addRow("Address:", addressEdit);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

bool EditAccountDialog::getEditedDetails(QWidget* parent, const QString& currentName, const QString& currentPhone,
                                          const QString& currentAddress, QString& outName, QString& outPhone,
                                          QString& outAddress) {
    EditAccountDialog dlg(currentName, currentPhone, currentAddress, parent);
    if (dlg.exec() != QDialog::Accepted) return false;
    outName = dlg.nameEdit->text().trimmed();
    outPhone = dlg.phoneEdit->text().trimmed();
    outAddress = dlg.addressEdit->text().trimmed();
    return true;
}
