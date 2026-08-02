#include "AtmDashboardPage.h"
#include "theme.h"
#include "utils.h"
#include "bankservice.h"
#include "smartsave.h"
#include "dialogs/AmountCategoryDialog.h"
#include "dialogs/TransferDialog.h"
#include "dialogs/ChangePinDialog.h"
#include "dialogs/GoalDialog.h"
#include "SuccessToast.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QPushButton>
#include <QMessageBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QTableWidget>
#include <QHeaderView>

AtmDashboardPage::AtmDashboardPage(std::vector<Account>& accountsRef, std::vector<Transaction>& transactionsRef,
                                    QWidget* parent)
    : QWidget(parent), accounts(accountsRef), transactions(transactionsRef) {
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    // --- Header bar --------------------------------------------------
    auto* header = new QFrame(this);
    header->setObjectName("HeaderBar");
    header->setFixedHeight(72);
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(28, 0, 28, 0);

    auto* headerTextLayout = new QVBoxLayout();
    nameLabel = new QLabel("");
    nameLabel->setStyleSheet("font-size: 17px; font-weight: 700;");
    accountNumberLabel = new QLabel("");
    accountNumberLabel->setStyleSheet("font-size: 12px; color: #CBD5E1;");
    headerTextLayout->addWidget(nameLabel);
    headerTextLayout->addWidget(accountNumberLabel);

    auto* logoutButton = new QPushButton("Logout");
    logoutButton->setObjectName("DangerButton");

    headerLayout->addLayout(headerTextLayout);
    headerLayout->addStretch(1);
    headerLayout->addWidget(logoutButton);
    outer->addWidget(header);

    // --- Body ----------------------------------------------------------
    auto* body = new QVBoxLayout();
    body->setContentsMargins(32, 24, 32, 24);
    body->setSpacing(20);

    auto* balanceCard = new QFrame(this);
    balanceCard->setObjectName("Card");
    Theme::applyCardShadow(balanceCard);
    auto* balanceLayout = new QVBoxLayout(balanceCard);
    balanceLayout->setContentsMargins(24, 20, 24, 20);

    auto* balanceCaption = new QLabel("Current Balance");
    balanceCaption->setObjectName("HintLabel");
    balanceLabel = new QLabel("Rs. 0.00");
    balanceLabel->setObjectName("BalanceLabel");

    goalLabel = new QLabel("");
    goalLabel->setObjectName("HintLabel");
    goalBar = new QProgressBar();
    goalBar->setRange(0, 100);
    goalBar->setTextVisible(true);
    goalBar->setVisible(false);

    balanceLayout->addWidget(balanceCaption);
    balanceLayout->addWidget(balanceLabel);
    balanceLayout->addSpacing(8);
    balanceLayout->addWidget(goalLabel);
    balanceLayout->addWidget(goalBar);

    body->addWidget(balanceCard);

    auto* actionsGrid = new QGridLayout();
    actionsGrid->setSpacing(14);
    auto* depositBtn = new QPushButton("Deposit");
    auto* withdrawBtn = new QPushButton("Withdraw");
    auto* transferBtn = new QPushButton("Transfer");
    auto* statementBtn = new QPushButton("Mini Statement");
    auto* changePinBtn = new QPushButton("Change PIN");
    auto* goalBtn = new QPushButton("Set Savings Goal");
    auto* spendingBtn = new QPushButton("My Spending");

    actionsGrid->addWidget(depositBtn, 0, 0);
    actionsGrid->addWidget(withdrawBtn, 0, 1);
    actionsGrid->addWidget(transferBtn, 0, 2);
    actionsGrid->addWidget(statementBtn, 0, 3);
    actionsGrid->addWidget(changePinBtn, 1, 0);
    actionsGrid->addWidget(goalBtn, 1, 1);
    actionsGrid->addWidget(spendingBtn, 1, 2);

    for (QPushButton* b : {depositBtn, withdrawBtn, transferBtn, statementBtn, changePinBtn, goalBtn, spendingBtn}) {
        b->setMinimumHeight(48);
        b->setCursor(Qt::PointingHandCursor);
    }

    body->addLayout(actionsGrid);
    body->addStretch(1);

    outer->addLayout(body);

    connect(logoutButton, &QPushButton::clicked, this, [this]() { emit logoutRequested(); });
    connect(depositBtn, &QPushButton::clicked, this, &AtmDashboardPage::onDeposit);
    connect(withdrawBtn, &QPushButton::clicked, this, &AtmDashboardPage::onWithdraw);
    connect(transferBtn, &QPushButton::clicked, this, &AtmDashboardPage::onTransfer);
    connect(statementBtn, &QPushButton::clicked, this, &AtmDashboardPage::onMiniStatement);
    connect(changePinBtn, &QPushButton::clicked, this, &AtmDashboardPage::onChangePin);
    connect(goalBtn, &QPushButton::clicked, this, &AtmDashboardPage::onSetGoal);
    connect(spendingBtn, &QPushButton::clicked, this, &AtmDashboardPage::onMySpending);
}

Account& AtmDashboardPage::currentAccount() {
    return accounts[currentIndex];
}

void AtmDashboardPage::openSession(int accountIndex) {
    currentIndex = accountIndex;
    refresh();
}

void AtmDashboardPage::refresh() {
    if (currentIndex < 0) return;
    Account& acc = currentAccount();
    nameLabel->setText(QString::fromStdString(acc.holderName));
    accountNumberLabel->setText("Account " + QString::fromStdString(Utils::formatAccountNumber(acc.accountNumber)) +
                                 " - " + QString::fromStdString(accountTypeToString(acc.type)));
    balanceLabel->setText(QString::fromStdString(Utils::formatCurrency(acc.balance)));

    if (acc.goalName.empty()) {
        goalLabel->setText("No savings goal set yet.");
        goalBar->setVisible(false);
    } else {
        goalLabel->setText(QString("Goal: %1  (%2 / %3)")
                                .arg(QString::fromStdString(acc.goalName))
                                .arg(QString::fromStdString(Utils::formatCurrency(acc.goalSaved)))
                                .arg(QString::fromStdString(Utils::formatCurrency(acc.goalTarget))));
        int percent = acc.goalTarget > 0 ? static_cast<int>((acc.goalSaved / acc.goalTarget) * 100.0) : 0;
        goalBar->setValue(std::min(100, std::max(0, percent)));
        goalBar->setVisible(true);
    }
}

// Shared result handler for every ATM action on this page: a successful
// result gets the animated tick toast, a failure is handed back as an
// error string for the caller to show (e.g. in a warning dialog).
namespace {
QString showResultAndReturnError(QWidget* parent, const BankService::Result& r) {
    if (r.success) {
        SuccessToast::show(parent, QString::fromStdString(r.message));
        return "";
    }
    return QString::fromStdString(r.message);
}
}

void AtmDashboardPage::onDeposit() {
    double amount = 0.0;
    QString category;
    if (!AmountCategoryDialog::getAmountAndCategory(this, "Deposit", "Amount to deposit:", amount, category)) return;

    BankService::Result r = BankService::deposit(currentAccount(), accounts, transactions, amount, category.toStdString());
    QString err = showResultAndReturnError(this, r);
    if (!err.isEmpty()) QMessageBox::warning(this, "Deposit failed", err);
    refresh();
}

void AtmDashboardPage::onWithdraw() {
    double amount = 0.0;
    QString category;
    if (!AmountCategoryDialog::getAmountAndCategory(this, "Withdraw", "Amount to withdraw:", amount, category)) return;

    BankService::Result r = BankService::withdraw(currentAccount(), accounts, transactions, amount, category.toStdString(), false);
    if (!r.success && r.needsConfirmation) {
        auto choice = QMessageBox::question(this, "Large withdrawal", QString::fromStdString(r.message) + "\n\nContinue?");
        if (choice != QMessageBox::Yes) { refresh(); return; }
        r = BankService::withdraw(currentAccount(), accounts, transactions, amount, category.toStdString(), true);
    }
    QString err = showResultAndReturnError(this, r);
    if (!err.isEmpty()) QMessageBox::warning(this, "Withdrawal failed", err);
    refresh();
}

void AtmDashboardPage::onTransfer() {
    long destAccount = 0;
    double amount = 0.0;
    QString category;
    if (!TransferDialog::getTransferDetails(this, destAccount, amount, category)) return;

    BankService::Result r = BankService::transfer(currentAccount(), accounts, transactions, destAccount,
                                                    amount, category.toStdString(), false);
    if (!r.success && r.needsConfirmation) {
        auto choice = QMessageBox::question(this, "Large transfer", QString::fromStdString(r.message) + "\n\nContinue?");
        if (choice != QMessageBox::Yes) { refresh(); return; }
        r = BankService::transfer(currentAccount(), accounts, transactions, destAccount,
                                   amount, category.toStdString(), true);
    }
    QString err = showResultAndReturnError(this, r);
    if (!err.isEmpty()) QMessageBox::warning(this, "Transfer failed", err);
    refresh();
}

void AtmDashboardPage::onMiniStatement() {
    std::vector<Transaction> recent = BankService::recentTransactions(transactions, currentAccount().accountNumber, 10);

    QDialog dlg(this);
    dlg.setWindowTitle("Mini Statement");
    dlg.resize(640, 360);
    auto* layout = new QVBoxLayout(&dlg);

    auto* table = new QTableWidget(static_cast<int>(recent.size()), 6, &dlg);
    table->setHorizontalHeaderLabels({"ID", "Type", "Amount", "Category", "When", "Balance After"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    for (size_t i = 0; i < recent.size(); i++) {
        const Transaction& t = recent[i];
        int row = static_cast<int>(i);
        table->setItem(row, 0, new QTableWidgetItem(QString::number(t.transactionId)));
        table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(transactionTypeToString(t.type))));
        table->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(Utils::formatCurrency(t.amount))));
        table->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(t.category)));
        table->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(t.timestamp)));
        table->setItem(row, 5, new QTableWidgetItem(QString::fromStdString(Utils::formatCurrency(t.resultingBalance))));
    }
    layout->addWidget(table);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    layout->addWidget(buttons);

    dlg.exec();
}

void AtmDashboardPage::onChangePin() {
    QString current, newPin, confirmPin;
    if (!ChangePinDialog::getPins(this, current, newPin, confirmPin)) return;

    BankService::Result r = BankService::changePin(currentAccount(), accounts, current.toStdString(),
                                                     newPin.toStdString(), confirmPin.toStdString());
    QString err = showResultAndReturnError(this, r);
    if (!err.isEmpty()) QMessageBox::warning(this, "Change PIN failed", err);
}

void AtmDashboardPage::onSetGoal() {
    Account& acc = currentAccount();
    if (!acc.goalName.empty()) {
        auto choice = QMessageBox::question(this, "Replace goal",
            QString("Current goal: %1 (%2 / %3). Replace it with a new goal?")
                .arg(QString::fromStdString(acc.goalName))
                .arg(QString::fromStdString(Utils::formatCurrency(acc.goalSaved)))
                .arg(QString::fromStdString(Utils::formatCurrency(acc.goalTarget))));
        if (choice != QMessageBox::Yes) return;
    }

    QString name;
    double target = 0.0;
    if (!GoalDialog::getGoal(this, name, target)) return;

    BankService::Result r = BankService::setSavingsGoal(acc, accounts, name.toStdString(), target);
    QString err = showResultAndReturnError(this, r);
    if (!err.isEmpty()) QMessageBox::warning(this, "Set goal failed", err);
    refresh();
}

void AtmDashboardPage::onMySpending() {
    Account& acc = currentAccount();
    std::vector<SmartSave::CategoryTotal> totals = SmartSave::computeSpendingByCategory(transactions, acc.accountNumber);

    QDialog dlg(this);
    dlg.setWindowTitle("My Spending");
    dlg.resize(420, 380);
    auto* layout = new QVBoxLayout(&dlg);

    if (totals.empty()) {
        layout->addWidget(new QLabel("No spending recorded yet."));
    } else {
        auto* table = new QTableWidget(static_cast<int>(totals.size()), 3, &dlg);
        table->setHorizontalHeaderLabels({"Category", "Total", "Count"});
        table->horizontalHeader()->setStretchLastSection(true);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        for (size_t i = 0; i < totals.size(); i++) {
            int row = static_cast<int>(i);
            table->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(totals[i].category)));
            table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(Utils::formatCurrency(totals[i].totalAmount))));
            table->setItem(row, 2, new QTableWidgetItem(QString::number(totals[i].count)));
        }
        layout->addWidget(table);
    }

    layout->addSpacing(10);
    if (acc.goalName.empty()) {
        layout->addWidget(new QLabel("No savings goal set yet."));
    } else {
        layout->addWidget(new QLabel(QString("Goal: %1  (%2 / %3)")
                                          .arg(QString::fromStdString(acc.goalName))
                                          .arg(QString::fromStdString(Utils::formatCurrency(acc.goalSaved)))
                                          .arg(QString::fromStdString(Utils::formatCurrency(acc.goalTarget)))));
        auto* bar = new QProgressBar(&dlg);
        int percent = acc.goalTarget > 0 ? static_cast<int>((acc.goalSaved / acc.goalTarget) * 100.0) : 0;
        bar->setRange(0, 100);
        bar->setValue(std::min(100, std::max(0, percent)));
        layout->addWidget(bar);
    }

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    layout->addWidget(buttons);

    dlg.exec();
}
