#include "AdminDashboardPage.h"
#include "theme.h"
#include "utils.h"
#include "bankservice.h"
#include "dialogs/OpenAccountDialog.h"
#include "dialogs/EditAccountDialog.h"
#include "dialogs/StatusDialog.h"
#include "dialogs/PinResetDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QFont>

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
    body->setSpacing(16);

    auto* toolbar = new QHBoxLayout();
    auto* newAccountBtn = new QPushButton("New Account");
    auto* editBtn = new QPushButton("Edit Selected");
    auto* statusBtn = new QPushButton("Change Status");
    auto* resetPinBtn = new QPushButton("Reset PIN");
    auto* historyBtn = new QPushButton("Account History");
    auto* bankHistoryBtn = new QPushButton("Bank-wide History");
    auto* eodBtn = new QPushButton("End-of-Day Summary");
    for (QPushButton* b : {editBtn, statusBtn, resetPinBtn, historyBtn, bankHistoryBtn, eodBtn}) {
        b->setObjectName("SecondaryButton");
    }
    toolbar->addWidget(newAccountBtn);
    toolbar->addWidget(editBtn);
    toolbar->addWidget(statusBtn);
    toolbar->addWidget(resetPinBtn);
    toolbar->addWidget(historyBtn);
    toolbar->addWidget(bankHistoryBtn);
    toolbar->addWidget(eodBtn);
    toolbar->addStretch(1);
    body->addLayout(toolbar);

    table = new QTableWidget(0, 5, this);
    table->setHorizontalHeaderLabels({"Account No.", "Holder", "Type", "Balance", "Status"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    body->addWidget(table);

    outer->addLayout(body);

    connect(backButton, &QPushButton::clicked, this, &AdminDashboardPage::backRequested);
    connect(newAccountBtn, &QPushButton::clicked, this, &AdminDashboardPage::onNewAccount);
    connect(editBtn, &QPushButton::clicked, this, &AdminDashboardPage::onEditAccount);
    connect(statusBtn, &QPushButton::clicked, this, &AdminDashboardPage::onChangeStatus);
    connect(resetPinBtn, &QPushButton::clicked, this, &AdminDashboardPage::onResetPin);
    connect(historyBtn, &QPushButton::clicked, this, &AdminDashboardPage::onAccountHistory);
    connect(bankHistoryBtn, &QPushButton::clicked, this, &AdminDashboardPage::onBankWideHistory);
    connect(eodBtn, &QPushButton::clicked, this, &AdminDashboardPage::onEndOfDaySummary);

    refresh();
}

void AdminDashboardPage::refresh() {
    table->setRowCount(static_cast<int>(accounts.size()));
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
    }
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
    historyTable->horizontalHeader()->setStretchLastSection(true);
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
    historyTable->horizontalHeader()->setStretchLastSection(true);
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
