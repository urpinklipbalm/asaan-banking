#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QComboBox>

struct NewAccountInput {
    QString name, phone, address, type, pin;
    double openingBalance = 0.0;
};

class OpenAccountDialog : public QDialog {
    Q_OBJECT
public:
    explicit OpenAccountDialog(QWidget* parent = nullptr);

    static bool getNewAccountDetails(QWidget* parent, NewAccountInput& out);

private:
    QLineEdit* nameEdit;
    QLineEdit* phoneEdit;
    QLineEdit* addressEdit;
    QComboBox* typeCombo;
    QLineEdit* balanceEdit;
    QLineEdit* pinEdit;

    void onAccept();
    NewAccountInput result;
};
