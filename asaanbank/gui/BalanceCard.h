// A custom-painted "credit card" style panel showing the logged-in
// customer's balance - a gradient background, a chip icon, a contactless
// icon, and the account details laid out like a real bank card. This is
// the GUI's answer to the plain white balance panel looking flat; every
// pixel is drawn with QPainter, no image assets needed.
#pragma once
#include <QWidget>
#include <QString>

class BalanceCard : public QWidget {
    Q_OBJECT
public:
    explicit BalanceCard(QWidget* parent = nullptr);

    void setAccountInfo(const QString& holderName, const QString& accountNumberFormatted,
                         const QString& accountType);
    void setBalance(const QString& balanceFormatted);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString holderName;
    QString accountNumberFormatted;
    QString accountType;
    QString balanceFormatted;
};
