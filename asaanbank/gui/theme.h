// Visual theme for the Asaan Bank desktop app: a shared color palette and
// one QSS stylesheet applied to the whole application in main.cpp. Keeping
// it in one place is what makes every screen look like the same app.
#pragma once
#include <QString>
#include <QWidget>
#include <QGraphicsDropShadowEffect>
#include <QColor>

namespace Theme {

// Color palette (also used directly in a few places, e.g. chart-ish bits,
// where QSS selectors alone aren't convenient).
inline const QString Navy        = "#152A4D"; // primary brand color
inline const QString NavyDark    = "#0E1E38";
inline const QString Teal        = "#1FB6A6"; // accent / primary action color
inline const QString TealDark    = "#189184";
inline const QString Background  = "#F1F5F9";
inline const QString CardBg      = "#FFFFFF";
inline const QString Border      = "#E2E8F0";
inline const QString TextPrimary = "#1E293B";
inline const QString TextMuted   = "#64748B";
inline const QString Success     = "#16A34A";
inline const QString Danger      = "#DC2626";
inline const QString Warning     = "#D97706";

// Gives a card/tile a soft drop shadow so it reads as "lifted" off the
// page - the one bit of visual polish QSS alone can't express.
inline void applyCardShadow(QWidget* widget) {
    auto* shadow = new QGraphicsDropShadowEffect(widget);
    shadow->setBlurRadius(28);
    shadow->setOffset(0, 6);
    shadow->setColor(QColor(21, 42, 77, 40)); // translucent navy
    widget->setGraphicsEffect(shadow);
}

inline QString stylesheet() {
    return R"(
        QWidget {
            background-color: #F1F5F9;
            color: #1E293B;
            font-family: "Segoe UI", "Helvetica Neue", Arial, sans-serif;
            font-size: 14px;
        }
        QMainWindow, QDialog { background-color: #F1F5F9; }

        /* Cards: any frame with objectName "Card" gets the elevated-panel look */
        QFrame#Card {
            background-color: #FFFFFF;
            border: 1px solid #E2E8F0;
            border-radius: 14px;
        }
        QFrame#HeaderBar {
            background-color: #152A4D;
            border: none;
        }
        QFrame#HeaderBar QLabel { color: #FFFFFF; }

        QLabel#TitleLabel   { font-size: 26px; font-weight: 700; color: #152A4D; }
        QLabel#SubtitleLabel{ font-size: 13px; color: #64748B; }
        QLabel#SectionLabel { font-size: 17px; font-weight: 700; color: #152A4D; }
        QLabel#BalanceLabel { font-size: 34px; font-weight: 700; color: #152A4D; }
        QLabel#HintLabel    { font-size: 12px; color: #64748B; }
        QLabel#ErrorLabel   { color: #DC2626; font-weight: 600; }
        QLabel#SuccessLabel { color: #16A34A; font-weight: 600; }

        QPushButton {
            background-color: #1FB6A6;
            color: white;
            border: none;
            border-radius: 8px;
            padding: 10px 18px;
            font-weight: 600;
        }
        QPushButton:hover  { background-color: #189184; }
        QPushButton:pressed{ background-color: #147268; }
        QPushButton:disabled { background-color: #B9C2CC; color: #EEF2F6; }

        QPushButton#SecondaryButton {
            background-color: transparent;
            color: #152A4D;
            border: 2px solid #152A4D;
            padding: 8px 16px;
        }
        QPushButton#SecondaryButton:hover { background-color: #E2E8F0; }

        QPushButton#DangerButton { background-color: #DC2626; }
        QPushButton#DangerButton:hover { background-color: #B91C1C; }

        QPushButton#NavTile {
            background-color: #FFFFFF;
            color: #152A4D;
            border: 1px solid #E2E8F0;
            border-radius: 12px;
            padding: 18px;
            font-size: 15px;
            font-weight: 600;
            text-align: left;
        }
        QPushButton#NavTile:hover { border: 1px solid #1FB6A6; background-color: #F0FDFB; }

        QLineEdit, QComboBox, QTextEdit {
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            padding: 8px 10px;
            background: white;
            selection-background-color: #1FB6A6;
        }
        QLineEdit:focus, QComboBox:focus { border: 2px solid #1FB6A6; }
        QComboBox::drop-down { border: none; width: 24px; }

        QTableWidget {
            background: white;
            border: 1px solid #E2E8F0;
            border-radius: 10px;
            gridline-color: #F1F5F9;
            selection-background-color: #D6F5F0;
            selection-color: #152A4D;
        }
        QHeaderView::section {
            background-color: #152A4D;
            color: white;
            padding: 8px;
            border: none;
            font-weight: 600;
        }
        QTableWidget::item { padding: 4px; }

        QProgressBar {
            border: 1px solid #E2E8F0;
            border-radius: 8px;
            background: #F1F5F9;
            text-align: center;
            font-weight: 600;
            color: #152A4D;
            height: 22px;
        }
        QProgressBar::chunk { background-color: #1FB6A6; border-radius: 7px; }

        QScrollBar:vertical { background: #F1F5F9; width: 10px; }
        QScrollBar::handle:vertical { background: #CBD5E1; border-radius: 5px; }
    )";
}

} // namespace Theme
