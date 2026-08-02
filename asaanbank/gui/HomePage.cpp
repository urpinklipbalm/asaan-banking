#include "HomePage.h"
#include "theme.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>

HomePage::HomePage(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);
    outer->addStretch(1);

    auto* title = new QLabel("ASAAN BANK");
    title->setObjectName("TitleLabel");
    title->setAlignment(Qt::AlignCenter);

    auto* subtitle = new QLabel("simple banking, clearly explained");
    subtitle->setObjectName("SubtitleLabel");
    subtitle->setAlignment(Qt::AlignCenter);

    outer->addWidget(title);
    outer->addWidget(subtitle);
    outer->addSpacing(40);

    auto* atmButton = new QPushButton("ATM\nCustomer Login");
    atmButton->setObjectName("NavTile");
    atmButton->setMinimumSize(220, 110);
    atmButton->setCursor(Qt::PointingHandCursor);

    auto* adminButton = new QPushButton("Admin Panel\nBank Staff");
    adminButton->setObjectName("NavTile");
    adminButton->setMinimumSize(220, 110);
    adminButton->setCursor(Qt::PointingHandCursor);

    auto* buttonRow = new QHBoxLayout();
    buttonRow->addStretch(1);
    buttonRow->addWidget(atmButton);
    buttonRow->addSpacing(24);
    buttonRow->addWidget(adminButton);
    buttonRow->addStretch(1);

    outer->addLayout(buttonRow);
    outer->addStretch(2);

    connect(atmButton, &QPushButton::clicked, this, &HomePage::atmRequested);
    connect(adminButton, &QPushButton::clicked, this, &HomePage::adminRequested);
}
