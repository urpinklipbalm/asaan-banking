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
#include "BalanceCard.h"
#include "IconTile.h"
#include "BarChart.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QPushButton>
#include <QMessageBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QToolButton>
#include <QColor>
#include <QDate>
#include <QScrollArea>
#include <algorithm>

namespace {

// Shared result handler for every ATM action on this page: a successful
// result gets the animated tick toast, a failure is handed back as an
// error string for the caller to show (e.g. in a warning dialog).
QString showResultAndReturnError(QWidget* parent, const BankService::Result& r) {
    if (r.success) {
        SuccessToast::show(parent, QString::fromStdString(r.message));
        return "";
    }
    return QString::fromStdString(r.message);
}

// Removes and deletes every widget/item a layout is holding, so a section
// (Top Categories, Recent Transactions) can be fully rebuilt from live
// data on every refresh() instead of accumulating stale rows.
void clearLayout(QLayout* layout) {
    QLayoutItem* item;
    while ((item = layout->takeAt(0)) != nullptr) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
}

// One row in the "Top Categories" card: a colored dot + name + amount on
// top, a thin proportional progress bar underneath.
QWidget* buildCategoryRow(const QString& name, double amount, int percent, const QColor& color) {
    auto* row = new QWidget();
    auto* v = new QVBoxLayout(row);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(5);

    auto* topRow = new QHBoxLayout();
    auto* dot = new QLabel();
    dot->setFixedSize(9, 9);
    dot->setStyleSheet(QString("background-color: %1; border-radius: 4px;").arg(color.name()));
    auto* nameLabel = new QLabel(name);
    nameLabel->setStyleSheet("font-weight: 600; color: #152A4D; font-size: 13px;");
    auto* amountLabel = new QLabel(QString::fromStdString(Utils::formatCurrency(amount)));
    amountLabel->setStyleSheet("color: #64748B; font-size: 12px;");
    topRow->addWidget(dot);
    topRow->addSpacing(6);
    topRow->addWidget(nameLabel);
    topRow->addStretch(1);
    topRow->addWidget(amountLabel);

    auto* bar = new QProgressBar();
    bar->setRange(0, 100);
    bar->setValue(percent);
    bar->setTextVisible(false);
    bar->setFixedHeight(7);
    bar->setStyleSheet(QString(
        "QProgressBar { background: #F1F5F9; border: none; border-radius: 3px; }"
        "QProgressBar::chunk { background-color: %1; border-radius: 3px; }"
    ).arg(color.name()));

    v->addLayout(topRow);
    v->addWidget(bar);
    return row;
}

// For a transfer leg, finds the other side's account holder name by
// following linkedTransactionId to the paired transaction, then looking
// up that transaction's account. Returns "" for non-transfers or if the
// linked side can't be found (shouldn't happen, but data is user-editable).
QString findCounterpartyName(const Transaction& t, const std::vector<Transaction>& allTransactions,
                              const std::vector<Account>& allAccounts) {
    if (t.type != TransactionType::TRANSFER_OUT && t.type != TransactionType::TRANSFER_IN) return "";
    if (t.linkedTransactionId == 0) return "";
    for (const Transaction& other : allTransactions) {
        if (other.transactionId != t.linkedTransactionId) continue;
        for (const Account& a : allAccounts) {
            if (a.accountNumber == other.accountNumber) return QString::fromStdString(a.holderName);
        }
        break;
    }
    return "";
}

// One row in the "Recent Transactions" card: category/type + date on the
// left, a signed colored amount on the right. For a transfer, the title
// becomes "To/From <name>" (via counterpartyName) so it reads as an actual
// person-to-person transfer instead of just a category label.
QWidget* buildTransactionRow(const Transaction& t, const QString& counterpartyName) {
    auto* row = new QFrame();
    row->setStyleSheet("QFrame { border: none; border-bottom: 1px solid #F1F5F9; }");
    auto* h = new QHBoxLayout(row);
    h->setContentsMargins(0, 10, 0, 10);

    bool isCredit = (t.type == TransactionType::DEPOSIT || t.type == TransactionType::TRANSFER_IN);
    bool isTransfer = (t.type == TransactionType::TRANSFER_OUT || t.type == TransactionType::TRANSFER_IN);
    QString cat = QString::fromStdString(t.category);
    QString catLabel = cat.isEmpty() ? QString::fromStdString(transactionTypeToString(t.type))
                                      : cat.left(1).toUpper() + cat.mid(1);

    QString title = catLabel;
    QString subtitle = QString::fromStdString(t.timestamp);
    QString titleColor = "#152A4D";
    if (isTransfer && !counterpartyName.isEmpty()) {
        title = (t.type == TransactionType::TRANSFER_OUT ? "To " : "From ") + counterpartyName;
        subtitle = catLabel + "  ·  " + subtitle;
        // Same dark-blue/light-blue pair used for the amount: money coming
        // in is the dark shade, money going out is the light shade - so a
        // sender's name reads as "received" or "sent" at a glance.
        titleColor = isCredit ? "#1E3A8A" : "#0284C7";
    }

    auto* leftCol = new QVBoxLayout();
    leftCol->setSpacing(2);
    auto* titleLabel = new QLabel(title);
    titleLabel->setStyleSheet(QString("font-weight: 600; color: %1; font-size: 13px;").arg(titleColor));
    auto* dateLabel = new QLabel(subtitle);
    dateLabel->setStyleSheet("font-size: 11px; color: #94A3B8;");
    leftCol->addWidget(titleLabel);
    leftCol->addWidget(dateLabel);

    auto* amountLabel = new QLabel(QString("%1%2").arg(isCredit ? "+" : "-")
                                        .arg(QString::fromStdString(Utils::formatCurrency(t.amount))));
    amountLabel->setStyleSheet(QString("font-weight: 700; font-size: 13px; color: %1;")
                                    .arg(isCredit ? "#1E3A8A" : "#0284C7"));

    h->addLayout(leftCol);
    h->addStretch(1);
    h->addWidget(amountLabel);
    return row;
}

} // namespace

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

    // --- Body ------------------------------------------------------------
    // Wrapped in a scroll area: this page grew a lot of content (balance
    // card, goal, weekly chart, top categories, recent transactions, quick
    // actions) - without scrolling, a window shorter than all of that
    // forces the layout to compress every widget below its minimum size
    // instead of just clipping, which is what made cards overlap.
    auto* bodyContainer = new QWidget();
    auto* body = new QVBoxLayout(bodyContainer);
    body->setContentsMargins(32, 24, 32, 24);
    body->setSpacing(20);

    // The custom-painted "credit card" panel - see BalanceCard.cpp. It
    // only shows the balance/account details; the savings goal gets its
    // own small card underneath so the main card doesn't get crowded.
    balanceCard = new BalanceCard(this);
    Theme::applyCardShadow(balanceCard);
    body->addWidget(balanceCard);

    // The three primary actions, promoted to solid-colored buttons right
    // under the card instead of buried in the Quick Actions tile grid, so
    // they're the first thing visible after the balance.
    auto makeQuickButton = [](const QString& text, const QString& bg, const QString& hoverBg) {
        auto* btn = new QPushButton(text);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setMinimumHeight(52);
        btn->setStyleSheet(QString(
            "QPushButton {"
            "  background-color: %1;"
            "  color: white;"
            "  border: none;"
            "  border-radius: 12px;"
            "  font-size: 15px;"
            "  font-weight: 700;"
            "}"
            "QPushButton:hover { background-color: %2; }"
        ).arg(bg, hoverBg));
        return btn;
    };
    auto* depositBtn  = makeQuickButton("↓  Deposit",  "#152A4D", "#0E1E38");
    auto* withdrawBtn = makeQuickButton("↑  Withdraw", "#1FB6A6", "#189184");
    auto* transferBtn = makeQuickButton("⇄  Transfer", "#0EA5E9", "#0284C7");

    auto* quickButtonsRow = new QHBoxLayout();
    quickButtonsRow->setSpacing(14);
    quickButtonsRow->addWidget(depositBtn, 1);
    quickButtonsRow->addWidget(withdrawBtn, 1);
    quickButtonsRow->addWidget(transferBtn, 1);
    body->addLayout(quickButtonsRow);

    auto* goalPanel = new QFrame(this);
    goalPanel->setObjectName("Card");
    Theme::applyCardShadow(goalPanel);
    auto* goalLayout = new QVBoxLayout(goalPanel);
    goalLayout->setContentsMargins(20, 14, 20, 14);
    goalLabel = new QLabel("");
    goalLabel->setObjectName("HintLabel");
    goalBar = new QProgressBar();
    goalBar->setRange(0, 100);
    goalBar->setTextVisible(true);
    goalLayout->addWidget(goalLabel);
    goalLayout->addWidget(goalBar);
    body->addWidget(goalPanel);

    // --- This Week / Top Categories row ---------------------------------
    // The "real dashboard" section: a spend-trend chart and a category
    // breakdown side by side, both rebuilt from live data in refresh().
    auto* weeklyLabel = new QLabel("This Week");
    weeklyLabel->setObjectName("SectionLabel");
    weeklyChart = new BarChart(this);

    auto makeLegendDot = [](const QColor& color, const QString& text) {
        auto* row = new QWidget();
        auto* h = new QHBoxLayout(row);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(6);
        auto* dot = new QLabel();
        dot->setFixedSize(9, 9);
        dot->setStyleSheet(QString("background-color: %1; border-radius: 4px;").arg(color.name()));
        auto* label = new QLabel(text);
        label->setStyleSheet("color: #64748B; font-size: 12px;");
        h->addWidget(dot);
        h->addWidget(label);
        return row;
    };
    auto* weeklyLegend = new QHBoxLayout();
    weeklyLegend->addWidget(makeLegendDot(QColor("#1E3A8A"), "Deposits"));
    weeklyLegend->addSpacing(14);
    weeklyLegend->addWidget(makeLegendDot(QColor("#38BDF8"), "Withdrawals"));
    weeklyLegend->addStretch(1);

    auto* weeklyCard = new QFrame(this);
    weeklyCard->setObjectName("Card");
    Theme::applyCardShadow(weeklyCard);
    auto* weeklyCardLayout = new QVBoxLayout(weeklyCard);
    weeklyCardLayout->setContentsMargins(20, 18, 20, 18);
    weeklyCardLayout->setSpacing(10);
    weeklyCardLayout->addWidget(weeklyLabel);
    weeklyCardLayout->addLayout(weeklyLegend);
    weeklyCardLayout->addWidget(weeklyChart);

    auto* categoriesLabel = new QLabel("Top Categories");
    categoriesLabel->setObjectName("SectionLabel");
    auto* categoriesListContainer = new QWidget();
    categoriesListLayout = new QVBoxLayout(categoriesListContainer);
    categoriesListLayout->setContentsMargins(0, 0, 0, 0);
    categoriesListLayout->setSpacing(14);

    auto* categoriesCard = new QFrame(this);
    categoriesCard->setObjectName("Card");
    Theme::applyCardShadow(categoriesCard);
    auto* categoriesCardLayout = new QVBoxLayout(categoriesCard);
    categoriesCardLayout->setContentsMargins(20, 18, 20, 18);
    categoriesCardLayout->setSpacing(14);
    categoriesCardLayout->addWidget(categoriesLabel);
    categoriesCardLayout->addWidget(categoriesListContainer);
    categoriesCardLayout->addStretch(1);

    auto* insightsRow = new QHBoxLayout();
    insightsRow->setSpacing(20);
    insightsRow->addWidget(weeklyCard, 3);
    insightsRow->addWidget(categoriesCard, 2);
    body->addLayout(insightsRow);

    // --- Recent Transactions ---------------------------------------------
    auto* recentLabel = new QLabel("Recent Transactions");
    recentLabel->setObjectName("SectionLabel");
    auto* recentListContainer = new QWidget();
    recentListLayout = new QVBoxLayout(recentListContainer);
    recentListLayout->setContentsMargins(0, 0, 0, 0);
    recentListLayout->setSpacing(0);

    auto* recentCard = new QFrame(this);
    recentCard->setObjectName("Card");
    Theme::applyCardShadow(recentCard);
    auto* recentCardLayout = new QVBoxLayout(recentCard);
    recentCardLayout->setContentsMargins(20, 18, 20, 10);
    recentCardLayout->setSpacing(10);
    recentCardLayout->addWidget(recentLabel);
    recentCardLayout->addWidget(recentListContainer);
    body->addWidget(recentCard);

    // The rest: Deposit/Withdraw/Transfer moved to prominent buttons above,
    // and My Spending was folded into the This Week/Top Categories cards
    // above - so what's left are the secondary actions, as one centered row.
    auto* statementBtn = IconTile::makeActionTile("≡", "Mini Statement",QColor("#152A4D"));
    auto* changePinBtn = IconTile::makeActionTile("••••","Change PIN",   QColor("#7C3AED"));
    auto* goalBtn      = IconTile::makeActionTile("★", "Set Goal",      QColor("#DB2777"));

    auto* actionsRow = new QHBoxLayout();
    actionsRow->setSpacing(12);
    actionsRow->addStretch(1);
    for (auto* tile : {statementBtn, changePinBtn, goalBtn}) actionsRow->addWidget(tile);
    actionsRow->addStretch(1);

    auto* sectionLabel = new QLabel("Quick Actions");
    sectionLabel->setObjectName("SectionLabel");

    auto* tilesCard = new QFrame(this);
    tilesCard->setObjectName("Card");
    Theme::applyCardShadow(tilesCard);
    auto* tilesLayout = new QVBoxLayout(tilesCard);
    tilesLayout->setContentsMargins(24, 20, 24, 24);
    tilesLayout->setSpacing(14);
    tilesLayout->addWidget(sectionLabel);
    tilesLayout->addLayout(actionsRow);

    body->addWidget(tilesCard);
    body->addStretch(1);

    auto* scrollArea = new QScrollArea(this);
    scrollArea->setWidget(bodyContainer);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setStyleSheet(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"
    );
    outer->addWidget(scrollArea);

    connect(logoutButton, &QPushButton::clicked, this, [this]() { emit logoutRequested(); });
    connect(depositBtn, &QPushButton::clicked, this, &AtmDashboardPage::onDeposit);
    connect(withdrawBtn, &QPushButton::clicked, this, &AtmDashboardPage::onWithdraw);
    connect(transferBtn, &QPushButton::clicked, this, &AtmDashboardPage::onTransfer);
    connect(statementBtn, &QToolButton::clicked, this, &AtmDashboardPage::onMiniStatement);
    connect(changePinBtn, &QToolButton::clicked, this, &AtmDashboardPage::onChangePin);
    connect(goalBtn, &QToolButton::clicked, this, &AtmDashboardPage::onSetGoal);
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

    balanceCard->setAccountInfo(QString::fromStdString(acc.holderName),
                                 QString::fromStdString(Utils::formatAccountNumber(acc.accountNumber)),
                                 QString::fromStdString(accountTypeToString(acc.type)));
    balanceCard->setBalance(QString::fromStdString(Utils::formatCurrency(acc.balance)));

    if (acc.goalName.empty()) {
        goalLabel->setText("No savings goal set yet - set one from the \"Set Goal\" tile below.");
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

    // --- This Week: deposits vs withdrawals per day, last 7 days --------
    static const char* dayNames[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    std::vector<BarChartEntry> weekEntries;
    QDate today = QDate::currentDate();
    for (int i = 6; i >= 0; i--) {
        QDate d = today.addDays(-i);
        QString dateStr = d.toString("yyyy-MM-dd");
        double deposited = 0.0, withdrawn = 0.0;
        for (const Transaction& t : transactions) {
            if (t.accountNumber != acc.accountNumber) continue;
            if (QString::fromStdString(t.timestamp.substr(0, 10)) != dateStr) continue;
            if (t.type == TransactionType::DEPOSIT || t.type == TransactionType::TRANSFER_IN) deposited += t.amount;
            else if (t.type == TransactionType::WITHDRAWAL || t.type == TransactionType::TRANSFER_OUT) withdrawn += t.amount;
        }
        BarChartEntry entry;
        entry.axisLabel = dayNames[d.dayOfWeek() % 7];
        entry.values = {deposited, withdrawn};
        entry.colors = {QColor("#1E3A8A"), QColor("#38BDF8")};
        weekEntries.push_back(entry);
    }
    weeklyChart->setEntries(weekEntries);

    // --- Top Categories ---------------------------------------------------
    clearLayout(categoriesListLayout);
    std::vector<SmartSave::CategoryTotal> catTotals =
        SmartSave::computeSpendingByCategory(transactions, acc.accountNumber);
    double grandTotal = 0.0;
    for (const auto& c : catTotals) grandTotal += c.totalAmount;
    static const QColor catPalette[] = {
        QColor("#1FB6A6"), QColor("#152A4D"), QColor("#D97706"),
        QColor("#7C3AED"), QColor("#DB2777"), QColor("#4F46E5")
    };
    if (catTotals.empty()) {
        auto* empty = new QLabel("No spending recorded yet.");
        empty->setStyleSheet("color: #94A3B8; font-size: 12px;");
        categoriesListLayout->addWidget(empty);
    } else {
        size_t shown = std::min<size_t>(catTotals.size(), 5);
        for (size_t i = 0; i < shown; i++) {
            int percent = grandTotal > 0 ? static_cast<int>((catTotals[i].totalAmount / grandTotal) * 100.0) : 0;
            QString name = QString::fromStdString(catTotals[i].category);
            if (name.isEmpty()) name = "general";
            name = name.left(1).toUpper() + name.mid(1);
            categoriesListLayout->addWidget(buildCategoryRow(name, catTotals[i].totalAmount, percent, catPalette[i % 6]));
        }
    }

    // --- Recent Transactions -----------------------------------------------
    clearLayout(recentListLayout);
    std::vector<Transaction> recent = BankService::recentTransactions(transactions, acc.accountNumber, 5);
    if (recent.empty()) {
        auto* empty = new QLabel("No transactions yet.");
        empty->setStyleSheet("color: #94A3B8; font-size: 12px; padding: 8px 0;");
        recentListLayout->addWidget(empty);
    } else {
        for (const Transaction& t : recent) {
            QString counterparty = findCounterpartyName(t, transactions, accounts);
            recentListLayout->addWidget(buildTransactionRow(t, counterparty));
        }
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
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch); // "When" gets the leftover space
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

