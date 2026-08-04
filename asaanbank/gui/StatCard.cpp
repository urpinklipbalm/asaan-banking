#include "StatCard.h"
#include "theme.h"
#include <QVBoxLayout>
#include <QHBoxLayout>

QFrame* StatCard::make(const QString& pillText, const QString& value, const QColor& bg, const QColor& fg,
                        QLabel** valueLabelOut) {
    auto* card = new QFrame();
    card->setObjectName("StatCard");
    card->setMinimumHeight(108);
    card->setStyleSheet(QString(
        "QFrame#StatCard { background-color: %1; border-radius: 18px; border: none; }"
    ).arg(bg.name()));
    Theme::applyCardShadow(card);

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(14);

    auto* pill = new QLabel(pillText);
    pill->setStyleSheet(QString(
        "background-color: rgba(%1, %2, %3, 30);"
        "color: %4;"
        "border: 1px solid rgba(%1, %2, %3, 90);"
        "border-radius: 10px;"
        "padding: 3px 12px;"
        "font-size: 11px;"
        "font-weight: 700;"
    ).arg(fg.red()).arg(fg.green()).arg(fg.blue()).arg(fg.name()));

    auto* pillRow = new QHBoxLayout();
    pillRow->addWidget(pill);
    pillRow->addStretch(1);

    auto* valueLabel = new QLabel(value);
    valueLabel->setStyleSheet(QString(
        "color: %1; font-size: 27px; font-weight: 800; background: transparent;"
    ).arg(fg.name()));

    layout->addLayout(pillRow);
    layout->addStretch(1);
    layout->addWidget(valueLabel);

    if (valueLabelOut) *valueLabelOut = valueLabel;
    return card;
}
