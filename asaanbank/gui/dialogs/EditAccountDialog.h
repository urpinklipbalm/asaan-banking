// Pre-filled with the account's current details. Same "leave blank to
// keep the existing value" convention as the console's edit screen -
// BankService::editAccountDetails() enforces that, this dialog just
// starts each field with the current value already typed in.
#pragma once
#include <QDialog>
#include <QLineEdit>

class EditAccountDialog : public QDialog {
    Q_OBJECT
public:
    EditAccountDialog(const QString& currentName, const QString& currentPhone,
                       const QString& currentAddress, QWidget* parent = nullptr);

    static bool getEditedDetails(QWidget* parent, const QString& currentName, const QString& currentPhone,
                                  const QString& currentAddress, QString& outName, QString& outPhone,
                                  QString& outAddress);

private:
    QLineEdit* nameEdit;
    QLineEdit* phoneEdit;
    QLineEdit* addressEdit;
};
