#include "HomePage.h"
#include "theme.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>

HomePage::HomePage(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);
    outer->addStretch(2);

    // A simple painted "logo" badge - a navy circle with the bank's
    // initial - so the home screen has a visual anchor instead of just
    // stacked text. No external image assets needed.
    auto* logoBadge = new QLabel("A");
    logoBadge->setFixedSize(76, 76);
    logoBadge->setAlignment(Qt::AlignCenter);
    logoBadge->setAttribute(Qt::WA_StyledBackground, true);
    logoBadge->setStyleSheet(
        "background-color: " + Theme::Navy + ";"
        "color: white;"
        "border-radius: 38px;"
        "font-size: 32px;"
        "font-weight: 800;");
    Theme::applyCardShadow(logoBadge);

    auto* logoRow = new QHBoxLayout();
    logoRow->addStretch(1);
    logoRow->addWidget(logoBadge);
    logoRow->addStretch(1);
    outer->addLayout(logoRow);
    outer->addSpacing(18);

    auto* title = new QLabel("ASAAN BANK");
    title->setObjectName("TitleLabel");
    title->setAlignment(Qt::AlignCenter);

    auto* subtitle = new QLabel("simple banking, clearly explained");
    subtitle->setObjectName("SubtitleLabel");
    subtitle->setAlignment(Qt::AlignCenter);

    outer->addWidget(title);
    outer->addWidget(subtitle);
    outer->addSpacing(48);

    // Flat solid-color buttons - both in the same navy/blue family (no
    // purple/indigo clash), no gradient, no emoji.
    auto* atmButton = new QPushButton("ATM\nCustomer Login");
    atmButton->setMinimumSize(240, 130);
    atmButton->setCursor(Qt::PointingHandCursor);
    atmButton->setStyleSheet(
        "QPushButton {"
        "  background-color: #152A4D;"
        "  color: white;"
        "  border: none;"
        "  border-radius: 20px;"
        "  padding: 18px;"
        "  font-size: 17px;"
        "  font-weight: 700;"
        "}"
        "QPushButton:hover { background-color: #0E1E38; }"
    );

    auto* adminButton = new QPushButton("Admin Panel\nBank Staff");
    adminButton->setMinimumSize(240, 130);
    adminButton->setCursor(Qt::PointingHandCursor);
    adminButton->setStyleSheet(
        "QPushButton {"
        "  background-color: #1D4ED8;"
        "  color: white;"
        "  border: none;"
        "  border-radius: 20px;"
        "  padding: 18px;"
        "  font-size: 17px;"
        "  font-weight: 700;"
        "}"
        "QPushButton:hover { background-color: #1E3A8A; }"
    );

    Theme::applyCardShadow(atmButton);
    Theme::applyCardShadow(adminButton);

    auto* buttonRow = new QHBoxLayout();
    buttonRow->addStretch(1);
    buttonRow->addWidget(atmButton);
    buttonRow->addSpacing(28);
    buttonRow->addWidget(adminButton);
    buttonRow->addStretch(1);

    outer->addLayout(buttonRow);
    outer->addStretch(3);

    connect(atmButton, &QPushButton::clicked, this, &HomePage::atmRequested);
    connect(adminButton, &QPushButton::clicked, this, &HomePage::adminRequested);
}
