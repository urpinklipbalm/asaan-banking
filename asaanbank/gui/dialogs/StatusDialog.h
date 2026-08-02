#pragma once
#include <QDialog>
#include <QComboBox>
#include "account.h"

class StatusDialog : public QDialog {
    Q_OBJECT
public:
    explicit StatusDialog(AccountStatus current, QWidget* parent = nullptr);

    static bool getNewStatus(QWidget* parent, AccountStatus current, AccountStatus& outStatus);

private:
    QComboBox* statusCombo;
    AccountStatus chosen;
};
