#include "AdminDashboardPage.h"
#include "theme.h"
#include "utils.h"
#include "bankservice.h"
#include "dialogs/OpenAccountDialog.h"
#include "dialogs/EditAccountDialog.h"
#include "dialogs/StatusDialog.h"
#include "dialogs/PinResetDialog.h"
#include "IconTile.h"
#include "StatCard.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QPushButton>
#include <QToolButton>
#include <QLabel>
#include <QLineEdit>
#include <QCheckBox>
#include <QDateEdit>
#include <QDate>
#include <QMessageBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QFont>
#include <QColor>

AdminDashboardPage::AdminDashboardPage(std::vector<Account>& accountsRef, std::vector<Transaction>& transactionsRef,
                                        QWidget* parent)
    : QWidget(parent), accounts(accountsRef), transactions(transactionsRef) {
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    auto* header = new QFrame(this);
    header->setObjectName("HeaderBar");
    header->setFixedHeight(72);
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(28, 0, 28, 0);
    auto* title = new QLabel("Admin Panel");
    title->setStyleSheet("font-size: 18px; font-weight: 700;");
    auto* backButton = new QPushButton("Back to Home");
    backButton->setObjectName("SecondaryButton");
    backButton->setStyleSheet("QPushButton#SecondaryButton { color: white; border-color: white; }");
    headerLayout->addWidget(title);
    headerLayout->addStretch(1);
    headerLayout->addWidget(backButton);
    outer->addWidget(header);

    auto* body = new QVBoxLayout();
    body->setContentsMargins(28, 20, 28, 20);
    body->setSpacing(20);

    // Headline numbers, the same "colored stat card" pattern reference
    // fintech dashboards lead with, so the panel isn't just a wall of
    // white cards. Values are filled in by refresh().
    auto* statsRow = new QHBoxLayout();
    statsRow->setSpacing(18);
    statsRow->addWidget(StatCard::make("TOTAL ACCOUNTS", "0", QColor(Theme::Navy), QColor("#FFFFFF"),
                                        &totalAccountsValue));
    statsRow->addWidget(StatCard::make("TOTAL BALANCE", "Rs. 0", QColor(Theme::Teal), QColor("#FFFFFF"),
                                        &totalBalanceValue));
    statsRow->addWidget(StatCard::make("LOCKED ACCOUNTS", "0", QColor("#FEF2F2"), QColor("#DC2626"),
                                        &lockedAccountsValue));
    body->addLayout(statsRow);

    // Same colored icon-tile pattern as the ATM dashboard, in a card of
    // its own above the accounts table. 9 tiles as two centered rows
    // (5 then 4) rather than a grid, so the last row isn't left with an
    // orphaned tile off to one side.
    auto* newAccountBtn  = IconTile::makeActionTile("+",     "New Account",       QColor("#16A34A"));
    auto* editBtn        = IconTile::makeActionTile("E",     "Edit Selected",     QColor("#1FB6A6"));
    auto* statusBtn      = IconTile::makeActionTile("⇄",     "Change Status",     QColor("#D97706"));
    auto* resetPinBtn    = IconTile::makeActionTile("••••",  "Reset PIN",         QColor("#7C3AED"));
    auto* historyBtn     = IconTile::makeActionTile("≡",     "Account History",   QColor("#152A4D"));
    auto* bankHistoryBtn = IconTile::makeActionTile("#",     "Bank-wide History", QColor("#4F46E5"));
    auto* eodBtn         = IconTile::makeActionTile("Σ",     "EOD Summary",       QColor("#DB2777"));
    auto* searchBtn      = IconTile::makeActionTile("🔍",    "Search / Filter",   QColor("#0EA5E9"));
    auto* lockedBtn      = IconTile::makeActionTile("🔒",    "Locked Accounts",   QColor("#DC2626"));

    auto* toolbarRow1 = new QHBoxLayout();
    toolbarRow1->setSpacing(10);
    toolbarRow1->addStretch(1);
    for (auto* tile : {newAccountBtn, editBtn, statusBtn, resetPinBtn, historyBtn}) toolbarRow1->addWidget(tile);
    toolbarRow1->addStretch(1);

    auto* toolbarRow2 = new QHBoxLayout();
    toolbarRow2->setSpacing(10);
    toolbarRow2->addStretch(1);
    for (auto* tile : {bankHistoryBtn, eodBtn, searchBtn, lockedBtn}) toolbarRow2->addWidget(tile);
    toolbarRow2->addStretch(1);

    auto* toolbar = new QVBoxLayout();
    toolbar->setSpacing(10);
    toolbar->addLayout(toolbarRow1);
    toolbar->addLayout(toolbarRow2);

    auto* toolbarLabel = new QLabel("Quick Actions");
    toolbarLabel->setObjectName("SectionLabel");

    auto* toolbarCard = new QFrame(this);
    toolbarCard->setObjectName("Card");
    Theme::applyCardShadow(toolbarCard);
    auto* toolbarCardLayout = new QVBoxLayout(toolbarCard);
    toolbarCardLayout->setContentsMargins(24, 20, 24, 24);
    toolbarCardLayout->setSpacing(14);
    toolbarCardLayout->addWidget(toolbarLabel);
    toolbarCardLayout->addLayout(toolbar);
    body->addWidget(toolbarCard);

    auto* tableLabel = new QLabel("All Accounts");
    tableLabel->setObjectName("SectionLabel");
    body->addWidget(tableLabel);

    table = new QTableWidget(0, 5, this);
    table->setHorizontalHeaderLabels({"Account No.", "Holder", "Type", "Balance", "Status"});
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch); // Holder gets the leftover space
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    Theme::applyCardShadow(table);
    body->addWidget(table);

    outer->addLayout(body);

    connect(backButton, &QPushButton::clicked, this, &AdminDashboardPage::backRequested);
    connect(newAccountBtn, &QToolButton::clicked, this, &AdminDashboardPage::onNewAccount);
    connect(editBtn, &QToolButton::clicked, this, &AdminDashboardPage::onEditAccount);
    connect(statusBtn, &QToolButton::clicked, this, &AdminDashboardPage::onChangeStatus);
    connect(resetPinBtn, &QToolButton::clicked, this, &AdminDashboardPage::onResetPin);
    connect(historyBtn, &QToolButton::clicked, this, &AdminDashboardPage::onAccountHistory);
    connect(bankHistoryBtn, &QToolButton::clicked, this, &AdminDashboardPage::onBankWideHistory);
    connect(eodBtn, &QToolButton::clicked, this, &AdminDashboardPage::onEndOfDaySummary);
    connect(searchBtn, &QToolButton::clicked, this, &AdminDashboardPage::onSearchFilterTransactions);
    connect(lockedBtn, &QToolButton::clicked, this, &AdminDashboardPage::onReviewLockedAccounts);

    refresh();
}

void AdminDashboardPage::refresh() {
    table->setRowCount(static_cast<int>(accounts.size()));
    double totalBalance = 0.0;
    int lockedCount = 0;
    for (size_t i = 0; i < accounts.size(); i++) {
        const Account& a = accounts[i];
        int row = static_cast<int>(i);
        auto* accNoItem = new QTableWidgetItem(QString::fromStdString(Utils::formatAccountNumber(a.accountNumber)));
        accNoItem->setData(Qt::UserRole, static_cast<qlonglong>(a.accountNumber));
        table->setItem(row, 0, accNoItem);
        table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(a.holderName)));
        table->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(accountTypeToString(a.type))));
        table->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(Utils::formatCurrency(a.balance))));
        table->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(accountStatusToString(a.status))));
        totalBalance += a.balance;
        if (a.failedPinAttempts >= MAX_PIN_ATTEMPTS) lockedCount++;
    }

    totalAccountsValue->setText(QString::number(accounts.size()));
    totalBalanceValue->setText(QString::fromStdString(Utils::formatCurrency(totalBalance)));
    lockedAccountsValue->setText(QString::number(lockedCount));
}

int AdminDashboardPage::selectedAccountIndex() {
    QList<QTableWidgetItem*> selected = table->selectedItems();
    if (selected.isEmpty()) return -1;
    // The selected item might be in any column; account number is stored
    // as UserRole data on column 0 of that row (see refresh()).
    int row = selected.first()->row();
    long accNum = table->item(row, 0)->data(Qt::UserRole).toLongLong();
    return Utils::findAccountIndex(accounts, accNum);
}

bool AdminDashboardPage::requireSelection() {
    if (selectedAccountIndex() == -1) {
        QMessageBox::information(this, "No account selected", "Select an account from the table first.");
        return false;
    }
    return true;
}

void AdminDashboardPage::onNewAccount() {
    NewAccountInput input;
    if (!OpenAccountDialog::getNewAccountDetails(this, input)) return;

    long newAccountNumber = 0;
    BankService::Result r = BankService::openAccount(accounts, transactions, input.name.toStdString(),
                                                       input.phone.toStdString(), input.address.toStdString(),
                                                       input.type.toStdString(), input.openingBalance,
                                                       input.pin.toStdString(), newAccountNumber);
    if (r.success) QMessageBox::information(this, "Account created", QString::fromStdString(r.message));
    else QMessageBox::warning(this, "Could not create account", QString::fromStdString(r.message));
    refresh();
}

void AdminDashboardPage::onEditAccount() {
    if (!requireSelection()) return;
    Account& acc = accounts[selectedAccountIndex()];

    QString name, phone, address;
    if (!EditAccountDialog::getEditedDetails(this, QString::fromStdString(acc.holderName),
                                              QString::fromStdString(acc.contactPhone),
                                              QString::fromStdString(acc.contactAddress),
                                              name, phone, address)) return;

    BankService::Result r = BankService::editAccountDetails(acc, accounts, name.toStdString(),
                                                              phone.toStdString(), address.toStdString());
    QMessageBox::information(this, "Account updated", QString::fromStdString(r.message));
    refresh();
}

void AdminDashboardPage::onChangeStatus() {
    if (!requireSelection()) return;
    Account& acc = accounts[selectedAccountIndex()];

    AccountStatus newStatus;
    if (!StatusDialog::getNewStatus(this, acc.status, newStatus)) return;

    BankService::Result r = BankService::setAccountStatus(acc, accounts, newStatus);
    QMessageBox::information(this, "Status updated", QString::fromStdString(r.message));
    refresh();
}

void AdminDashboardPage::onResetPin() {
    if (!requireSelection()) return;
    Account& acc = accounts[selectedAccountIndex()];

    QString newPin;
    if (!PinResetDialog::getNewPin(this, newPin)) return;

    BankService::Result r = BankService::resetPinAndClearLockout(acc, accounts, newPin.toStdString());
    if (r.success) QMessageBox::information(this, "PIN reset", QString::fromStdString(r.message));
    else QMessageBox::warning(this, "Could not reset PIN", QString::fromStdString(r.message));
}

void AdminDashboardPage::onAccountHistory() {
    if (!requireSelection()) return;
    Account& acc = accounts[selectedAccountIndex()];
    std::vector<Transaction> history = BankService::accountHistory(transactions, acc.accountNumber);

    QDialog dlg(this);
    dlg.setWindowTitle("Transaction History - " + QString::fromStdString(acc.holderName));
    dlg.resize(640, 400);
    auto* layout = new QVBoxLayout(&dlg);

    auto* historyTable = new QTableWidget(static_cast<int>(history.size()), 6, &dlg);
    historyTable->setHorizontalHeaderLabels({"ID", "Type", "Amount", "Category", "When", "Balance After"});
    historyTable->verticalHeader()->setVisible(false);
    historyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    historyTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch); // "When" gets the leftover space
    historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    for (size_t i = 0; i < history.size(); i++) {
        const Transaction& t = history[i];
        int row = static_cast<int>(i);
        historyTable->setItem(row, 0, new QTableWidgetItem(QString::number(t.transactionId)));
        historyTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(transactionTypeToString(t.type))));
        historyTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(Utils::formatCurrency(t.amount))));
        historyTable->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(t.category)));
        historyTable->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(t.timestamp)));
        historyTable->setItem(row, 5, new QTableWidgetItem(QString::fromStdString(Utils::formatCurrency(t.resultingBalance))));
    }
    layout->addWidget(historyTable);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    layout->addWidget(buttons);
    dlg.exec();
}

void AdminDashboardPage::onBankWideHistory() {
    QDialog dlg(this);
    dlg.setWindowTitle("Transaction History - Whole Bank");
    dlg.resize(720, 440);
    auto* layout = new QVBoxLayout(&dlg);

    auto* historyTable = new QTableWidget(static_cast<int>(transactions.size()), 7, &dlg);
    historyTable->setHorizontalHeaderLabels({"ID", "Acc No.", "Type", "Amount", "Category", "When", "Balance After"});
    historyTable->verticalHeader()->setVisible(false);
    historyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    historyTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch); // "When" gets the leftover space
    historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    for (size_t i = 0; i < transactions.size(); i++) {
        const Transaction& t = transactions[i];
        int row = static_cast<int>(i);
        historyTable->setItem(row, 0, new QTableWidgetItem(QString::number(t.transactionId)));
        historyTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(Utils::formatAccountNumber(t.accountNumber))));
        historyTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(transactionTypeToString(t.type))));
        historyTable->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(Utils::formatCurrency(t.amount))));
        historyTable->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(t.category)));
        historyTable->setItem(row, 5, new QTableWidgetItem(QString::fromStdString(t.timestamp)));
        historyTable->setItem(row, 6, new QTableWidgetItem(QString::fromStdString(Utils::formatCurrency(t.resultingBalance))));
    }
    layout->addWidget(historyTable);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    layout->addWidget(buttons);
    dlg.exec();
}

void AdminDashboardPage::onEndOfDaySummary() {
    BankService::EndOfDaySummary s = BankService::computeEndOfDaySummary(accounts, transactions);
    QString text = QString(
        "Date: %1\n\n"
        "Total deposits today: %2\n"
        "Total withdrawals today: %3\n"
        "Active accounts: %4\n\n"
        "By account type:\n"
        "                Money In            Money Out\n"
        "Savings         %5          %6\n"
        "Current         %7          %8")
        .arg(QString::fromStdString(s.date))
        .arg(QString::fromStdString(Utils::formatCurrency(s.totalDeposits)))
        .arg(QString::fromStdString(Utils::formatCurrency(s.totalWithdrawals)))
        .arg(s.activeAccountCount)
        .arg(QString::fromStdString(Utils::formatCurrency(s.byTypeMatrix[0][0])))
        .arg(QString::fromStdString(Utils::formatCurrency(s.byTypeMatrix[0][1])))
        .arg(QString::fromStdString(Utils::formatCurrency(s.byTypeMatrix[1][0])))
        .arg(QString::fromStdString(Utils::formatCurrency(s.byTypeMatrix[1][1])));
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("End-of-Day Summary");
    msgBox.setText(text);
    msgBox.setFont(QFont("Menlo, Consolas, monospace"));
    msgBox.exec();
}

void AdminDashboardPage::onSearchFilterTransactions() {
    QDialog dlg(this);
    dlg.setWindowTitle("Search / Filter Transactions");
    dlg.resize(760, 480);
    auto* layout = new QVBoxLayout(&dlg);

    auto* filterRow = new QHBoxLayout();
    auto* categoryEdit = new QLineEdit(&dlg);
    categoryEdit->setPlaceholderText("Category contains...");
    auto* fromCheck = new QCheckBox("From", &dlg);
    auto* fromDate = new QDateEdit(QDate::currentDate(), &dlg);
    fromDate->setCalendarPopup(true);
    fromDate->setEnabled(false);
    auto* toCheck = new QCheckBox("To", &dlg);
    auto* toDate = new QDateEdit(QDate::currentDate(), &dlg);
    toDate->setCalendarPopup(true);
    toDate->setEnabled(false);
    auto* searchButton = new QPushButton("Search", &dlg);

    filterRow->addWidget(categoryEdit, 1);
    filterRow->addWidget(fromCheck);
    filterRow->addWidget(fromDate);
    filterRow->addWidget(toCheck);
    filterRow->addWidget(toDate);
    filterRow->addWidget(searchButton);
    layout->addLayout(filterRow);

    connect(fromCheck, &QCheckBox::toggled, fromDate, &QDateEdit::setEnabled);
    connect(toCheck, &QCheckBox::toggled, toDate, &QDateEdit::setEnabled);

    auto* resultsTable = new QTableWidget(0, 7, &dlg);
    resultsTable->setHorizontalHeaderLabels({"ID", "Acc No.", "Type", "Amount", "Category", "When", "Balance After"});
    resultsTable->verticalHeader()->setVisible(false);
    resultsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    resultsTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch); // "When" gets the leftover space
    resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(resultsTable);

    // Filters `transactions` by an optional category substring (case-insensitive)
    // and/or an optional from/to date, mirroring Admin::searchFilterTransactions
    // in the console app.
    auto runSearch = [this, categoryEdit, fromCheck, fromDate, toCheck, toDate, resultsTable]() {
        QString categoryLower = categoryEdit->text().trimmed().toLower();
        QString fromStr = fromCheck->isChecked() ? fromDate->date().toString("yyyy-MM-dd") : QString();
        QString toStr = toCheck->isChecked() ? toDate->date().toString("yyyy-MM-dd") : QString();

        std::vector<Transaction> matches;
        for (const Transaction& t : transactions) {
            if (!categoryLower.isEmpty() &&
                !QString::fromStdString(t.category).toLower().contains(categoryLower)) continue;
            QString date = QString::fromStdString(t.timestamp.substr(0, 10));
            if (!fromStr.isEmpty() && date < fromStr) continue;
            if (!toStr.isEmpty() && date > toStr) continue;
            matches.push_back(t);
        }

        resultsTable->setRowCount(static_cast<int>(matches.size()));
        for (size_t i = 0; i < matches.size(); i++) {
            const Transaction& t = matches[i];
            int row = static_cast<int>(i);
            resultsTable->setItem(row, 0, new QTableWidgetItem(QString::number(t.transactionId)));
            resultsTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(Utils::formatAccountNumber(t.accountNumber))));
            resultsTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(transactionTypeToString(t.type))));
            resultsTable->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(Utils::formatCurrency(t.amount))));
            resultsTable->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(t.category)));
            resultsTable->setItem(row, 5, new QTableWidgetItem(QString::fromStdString(t.timestamp)));
            resultsTable->setItem(row, 6, new QTableWidgetItem(QString::fromStdString(Utils::formatCurrency(t.resultingBalance))));
        }
    };
    connect(searchButton, &QPushButton::clicked, runSearch);
    connect(categoryEdit, &QLineEdit::returnPressed, runSearch);
    runSearch(); // show the full list until the admin filters it

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dlg);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    layout->addWidget(buttons);
    dlg.exec();
}

void AdminDashboardPage::onReviewLockedAccounts() {
    QDialog dlg(this);
    dlg.setWindowTitle("Review Locked Accounts");
    dlg.resize(640, 400);
    auto* layout = new QVBoxLayout(&dlg);

    auto* infoLabel = new QLabel(
        "Accounts locked out after 3 failed PIN attempts. Select one and unlock it below.", &dlg);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);

    auto* lockedTable = new QTableWidget(0, 5, &dlg);
    lockedTable->setHorizontalHeaderLabels({"Account No.", "Holder", "Type", "Balance", "Status"});
    lockedTable->verticalHeader()->setVisible(false);
    lockedTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    lockedTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch); // Holder gets the leftover space
    lockedTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    lockedTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    lockedTable->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(lockedTable);

    auto populate = [this, lockedTable]() {
        std::vector<const Account*> locked;
        for (const Account& a : accounts) {
            if (a.failedPinAttempts >= MAX_PIN_ATTEMPTS) locked.push_back(&a);
        }
        lockedTable->setRowCount(static_cast<int>(locked.size()));
        for (size_t i = 0; i < locked.size(); i++) {
            const Account* a = locked[i];
            int row = static_cast<int>(i);
            auto* accNoItem = new QTableWidgetItem(QString::fromStdString(Utils::formatAccountNumber(a->accountNumber)));
            accNoItem->setData(Qt::UserRole, static_cast<qlonglong>(a->accountNumber));
            lockedTable->setItem(row, 0, accNoItem);
            lockedTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(a->holderName)));
            lockedTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(accountTypeToString(a->type))));
            lockedTable->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(Utils::formatCurrency(a->balance))));
            lockedTable->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(accountStatusToString(a->status))));
        }
    };
    populate();

    auto* unlockButton = new QPushButton("Unlock Selected", &dlg);
    auto* buttonRow = new QHBoxLayout();
    buttonRow->addStretch(1);
    buttonRow->addWidget(unlockButton);
    layout->addLayout(buttonRow);

    connect(unlockButton, &QPushButton::clicked, [this, &dlg, lockedTable, populate]() {
        QList<QTableWidgetItem*> selected = lockedTable->selectedItems();
        if (selected.isEmpty()) {
            QMessageBox::information(&dlg, "No account selected", "Select a locked account from the table first.");
            return;
        }
        long accNum = lockedTable->item(selected.first()->row(), 0)->data(Qt::UserRole).toLongLong();
        int idx = Utils::findAccountIndex(accounts, accNum);
        if (idx == -1) return;

        QString newPin;
        if (!PinResetDialog::getNewPin(&dlg, newPin)) return;

        BankService::Result r = BankService::resetPinAndClearLockout(accounts[idx], accounts, newPin.toStdString());
        if (r.success) QMessageBox::information(&dlg, "Account unlocked", QString::fromStdString(r.message));
        else QMessageBox::warning(&dlg, "Could not unlock account", QString::fromStdString(r.message));

        populate();
        refresh();
    });

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dlg);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    layout->addWidget(buttons);
    dlg.exec();
}
