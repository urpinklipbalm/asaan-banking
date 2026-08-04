// A small form dialog collecting an amount + optional category - reused
// for both Deposit and Withdraw (the caller only changes the title/label).
#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QComboBox>

class AmountCategoryDialog : public QDialog {
    Q_OBJECT
public:
    AmountCategoryDialog(const QString& title, const QString& amountLabel, QWidget* parent = nullptr);

    // Convenience: shows the dialog modally, returns true if the user
    // accepted (fills outAmount/outCategory), false if cancelled.
    static bool getAmountAndCategory(QWidget* parent, const QString& title, const QString& amountLabel,
                                      double& outAmount, QString& outCategory);

private:
    QLineEdit* amountEdit;
    QComboBox* categoryCombo;

    void onAccept();
    double amount = 0.0;
    QString category;
};
