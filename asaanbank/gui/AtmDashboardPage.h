#pragma once
#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>
#include <vector>
#include "account.h"
#include "transaction.h"

class BalanceCard;
class BarChart;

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
    BalanceCard* balanceCard;
    QLabel* goalLabel;
    QProgressBar* goalBar;

    // The "real dashboard" section below the balance card: this week's
    // spend trend, a top-categories breakdown, and a recent-transactions
    // list - all rebuilt from live data each refresh().
    BarChart* weeklyChart;
    QVBoxLayout* categoriesListLayout;
    QVBoxLayout* recentListLayout;

    Account& currentAccount();
    void refresh();

    void onDeposit();
    void onWithdraw();
    void onTransfer();
    void onMiniStatement();
    void onChangePin();
    void onSetGoal();
};
