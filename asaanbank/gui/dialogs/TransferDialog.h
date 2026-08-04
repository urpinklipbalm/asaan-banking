#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QComboBox>

class TransferDialog : public QDialog {
    Q_OBJECT
public:
    explicit TransferDialog(QWidget* parent = nullptr);

    static bool getTransferDetails(QWidget* parent, long& outDestAccount,
                                    double& outAmount, QString& outCategory);

private:
    QLineEdit* destEdit;
    QLineEdit* amountEdit;
    QComboBox* categoryCombo;

    void onAccept();
    long destAccount = 0;
    double amount = 0.0;
    QString category;
};
