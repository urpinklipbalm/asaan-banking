#include "BalanceCard.h"
#include <QPainter>
#include <QPainterPath>
#include <QFont>

BalanceCard::BalanceCard(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(190);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void BalanceCard::setAccountInfo(const QString& holder, const QString& accNum, const QString& type) {
    holderName = holder;
    accountNumberFormatted = accNum;
    accountType = type;
    update();
}

void BalanceCard::setBalance(const QString& balance) {
    balanceFormatted = balance;
    update();
}

void BalanceCard::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QRectF rect(0, 0, width(), height());
    QPainterPath cardPath;
    cardPath.addRoundedRect(rect, 22, 22);
    painter.fillPath(cardPath, QColor("#152A4D"));

    // A faint decorative circle, like a watermark, so the card doesn't
    // read as one flat gradient rectangle.
    painter.setClipPath(cardPath);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 18));
    painter.drawEllipse(QPointF(width() - 30, -10), 140, 140);
    painter.setClipping(false);

    const int pad = 28;

    // Wordmark.
    painter.setPen(QColor(255, 255, 255, 220));
    QFont wordFont = painter.font();
    wordFont.setPointSize(11);
    wordFont.setBold(true);
    wordFont.setLetterSpacing(QFont::AbsoluteSpacing, 2);
    painter.setFont(wordFont);
    painter.drawText(QRectF(pad, 16, width() - 2 * pad, 20), Qt::AlignLeft | Qt::AlignVCenter, "ASAAN BANK");

    // Chip icon.
    QRectF chipRect(pad, 46, 40, 30);
    QPainterPath chipPath;
    chipPath.addRoundedRect(chipRect, 6, 6);
    painter.fillPath(chipPath, QColor("#E8C873"));
    painter.setPen(QPen(QColor("#B8944A"), 1));
    painter.drawLine(QPointF(chipRect.left(), chipRect.center().y()), QPointF(chipRect.right(), chipRect.center().y()));
    painter.drawLine(QPointF(chipRect.center().x(), chipRect.top()), QPointF(chipRect.center().x(), chipRect.bottom()));

    // Contactless icon (three concentric arcs), top-right.
    painter.setPen(QPen(QColor(255, 255, 255, 200), 2.5));
    QPointF wifiCenter(width() - pad - 6, 58);
    for (int i = 1; i <= 3; i++) {
        QRectF arcRect(wifiCenter.x() - i * 7, wifiCenter.y() - i * 7, i * 14, i * 14);
        painter.drawArc(arcRect, -45 * 16, 90 * 16);
    }

    // Balance.
    painter.setPen(QColor(255, 255, 255, 190));
    QFont capFont = painter.font();
    capFont.setPointSize(10);
    capFont.setBold(false);
    painter.setFont(capFont);
    painter.drawText(QRectF(pad, 92, width() - 2 * pad, 18), Qt::AlignLeft | Qt::AlignVCenter, "Current Balance");

    painter.setPen(Qt::white);
    QFont balFont = painter.font();
    balFont.setPointSize(26);
    balFont.setBold(true);
    painter.setFont(balFont);
    painter.drawText(QRectF(pad, 110, width() - 2 * pad, 40), Qt::AlignLeft | Qt::AlignVCenter, balanceFormatted);

    // Bottom row: holder name, account number (card-number style), type badge.
    painter.setPen(QColor(255, 255, 255, 235));
    QFont nameFont = painter.font();
    nameFont.setPointSize(11);
    nameFont.setBold(true);
    nameFont.setLetterSpacing(QFont::AbsoluteSpacing, 1);
    painter.setFont(nameFont);
    painter.drawText(QRectF(pad, height() - 46, width() * 0.55, 22), Qt::AlignLeft | Qt::AlignVCenter,
                      holderName.toUpper());

    QFont numFont = painter.font();
    numFont.setPointSize(11);
    numFont.setBold(false);
    numFont.setLetterSpacing(QFont::AbsoluteSpacing, 2);
    painter.setFont(numFont);
    painter.setPen(QColor(255, 255, 255, 190));
    painter.drawText(QRectF(pad, height() - 24, width() * 0.6, 20), Qt::AlignLeft | Qt::AlignVCenter,
                      accountNumberFormatted);

    QFont typeFont = painter.font();
    typeFont.setPointSize(12);
    typeFont.setBold(true);
    typeFont.setItalic(true);
    painter.setFont(typeFont);
    painter.setPen(Qt::white);
    painter.drawText(QRectF(width() - pad - 130, height() - 40, 130, 30), Qt::AlignRight | Qt::AlignVCenter,
                      accountType);
}
