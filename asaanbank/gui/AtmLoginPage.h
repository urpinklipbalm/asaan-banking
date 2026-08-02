#pragma once
#include <QWidget>
#include <QLineEdit>
#include <QLabel>
#include <vector>
#include "account.h"

class AtmLoginPage : public QWidget {
    Q_OBJECT
public:
    explicit AtmLoginPage(std::vector<Account>& accounts, QWidget* parent = nullptr);

    // Clears the fields and any error message - called whenever this page
    // is shown, so a previous failed attempt doesn't linger.
    void resetForm();

signals:
    void loginSucceeded(int accountIndex);
    void backRequested();

private:
    std::vector<Account>& accounts;
    QLineEdit* accountNumberEdit;
    QLineEdit* pinEdit;
    QLabel* errorLabel;

    void attemptLogin();
};
