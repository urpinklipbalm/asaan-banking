#pragma once
#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include <vector>
#include "account.h"
#include "transaction.h"

class AtmDashboardPage : public QWidget {
    Q_OBJECT
public:
    AtmDashboardPage(std::vector<Account>& accounts, std::vector<Transaction>& transactions,
                      QWidget* parent = nullptr);

    // Called right after a successful login to start showing this account.
    void openSession(int accountIndex);

signals:
    void logoutRequested();

private:
    std::vector<Account>& accounts;
    std::vector<Transaction>& transactions;
    int currentIndex = -1;

    QLabel* nameLabel;
    QLabel* accountNumberLabel;
    QLabel* balanceLabel;
    QLabel* goalLabel;
    QProgressBar* goalBar;

    Account& currentAccount();
    void refresh();

    void onDeposit();
    void onWithdraw();
    void onTransfer();
    void onMiniStatement();
    void onChangePin();
    void onSetGoal();
    void onMySpending();
};
