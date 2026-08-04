#pragma once
#include <QWidget>
#include <QTableWidget>
#include <QLabel>
#include <vector>
#include "account.h"
#include "transaction.h"

class AdminDashboardPage : public QWidget {
    Q_OBJECT
public:
    AdminDashboardPage(std::vector<Account>& accounts, std::vector<Transaction>& transactions,
                        QWidget* parent = nullptr);

    // Called whenever this page is shown, so it always reflects the
    // latest data (e.g. after an ATM session changed something).
    void refresh();

signals:
    void backRequested();

private:
    std::vector<Account>& accounts;
    std::vector<Transaction>& transactions;
    QTableWidget* table;

    // Headline numbers shown as colored stat cards above the Quick
    // Actions grid; kept up to date in refresh().
    QLabel* totalAccountsValue;
    QLabel* totalBalanceValue;
    QLabel* lockedAccountsValue;

    // -1 if nothing is selected.
    int selectedAccountIndex();
    bool requireSelection(); // shows a warning and returns false if nothing is selected

    void onNewAccount();
    void onEditAccount();
    void onChangeStatus();
    void onResetPin();
    void onAccountHistory();
    void onBankWideHistory();
    void onEndOfDaySummary();
    void onSearchFilterTransactions();
    void onReviewLockedAccounts();
};
