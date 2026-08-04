// Visual theme for the Asaan Bank desktop app: a shared color palette and
// one QSS stylesheet applied to the whole application in main.cpp. Keeping
// it in one place is what makes every screen look like the same app.
#pragma once
#include <QString>
#include <QWidget>
#include <QColor>
#include <QGraphicsDropShadowEffect>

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
// page, the way the reference fintech app screenshots do - QSS alone
// can't express a real blurred shadow. Safe to use here because
// MainWindow switches pages instantly (no QGraphicsOpacityEffect on the
// page itself) - a widget's own QGraphicsEffect is only unstable when
// it's nested inside another widget's QGraphicsEffect.
inline void applyCardShadow(QWidget* widget) {
    auto* shadow = new QGraphicsDropShadowEffect(widget);
    shadow->setBlurRadius(32);
    shadow->setOffset(0, 8);
    shadow->setColor(QColor(21, 42, 77, 45)); // translucent navy
    widget->setGraphicsEffect(shadow);
}

inline QString stylesheet() {
    return R"(
        /* IMPORTANT: background-color is only ever set on top-level
           containers (windows, dialogs, our page classes) - never on the
           generic QWidget selector. Styling QWidget's background paints
           every single child widget (every QLabel, every layout spacer)
           with its own opaque rectangle, which is what breaks a colored
           header bar into a patchwork of mismatched boxes. Labels/buttons
           stay transparent by default and simply show whatever they're
           sitting on. */
        QWidget {
            color: #1E293B;
            font-family: "Segoe UI", "Helvetica Neue", Arial, sans-serif;
            font-size: 14px;
        }
        QMainWindow, QDialog, QStackedWidget,
        HomePage, AtmLoginPage, AtmDashboardPage, AdminDashboardPage {
            background-color: #F1F5F9;
        }
        QLabel { background: transparent; }

        /* Cards: any frame with objectName "Card" gets the elevated-panel
           look. The actual shadow is a QGraphicsDropShadowEffect applied
           in code (see Theme::applyCardShadow) - this border is just the
           crisp edge that sits on top of it. */
        QFrame#Card {
            background-color: #FFFFFF;
            border: 1px solid #E7ECF3;
            border-radius: 18px;
        }
        QFrame#HeaderBar {
            background-color: #152A4D;
            border: none;
        }
        QFrame#HeaderBar QLabel { color: #FFFFFF; background: transparent; }

        QLabel#TitleLabel   { font-size: 26px; font-weight: 700; color: #152A4D; }
        QLabel#SubtitleLabel{ font-size: 13px; color: #64748B; }
        QLabel#SectionLabel { font-size: 17px; font-weight: 700; color: #152A4D; }
        QLabel#BalanceLabel { font-size: 34px; font-weight: 700; color: #152A4D; }
        QLabel#HintLabel    { font-size: 12px; color: #64748B; }
        QLabel#ErrorLabel   { color: #DC2626; font-weight: 600; }
        QLabel#SuccessLabel { color: #16A34A; font-weight: 600; }

        /* A small rounded "eyebrow" tag - sits above a section's content
           the way the reference dashboards label a block before its main
           number/table (e.g. a colored pill reading "TOTAL BALANCE"). */
        QLabel#EyebrowLabel {
            font-size: 11px;
            font-weight: 700;
            color: #64748B;
            background-color: #EEF2F7;
            border-radius: 10px;
            padding: 3px 12px;
        }

        QPushButton {
            background-color: #1FB6A6;
            color: white;
            border: none;
            border-radius: 10px;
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

        QPushButton#DangerButton { background-color: #C0392B; }
        QPushButton#DangerButton:hover { background-color: #A93226; }

        QPushButton#NavTile {
            background-color: #FFFFFF;
            color: #152A4D;
            border: 2px solid #E2E8F0;
            border-radius: 20px;
            padding: 18px;
            font-size: 17px;
            font-weight: 700;
        }
        QPushButton#NavTile:hover {
            border: 2px solid #1FB6A6;
            background-color: #F0FDFB;
        }

        QLineEdit, QComboBox, QDateEdit, QTextEdit {
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            padding: 8px 10px;
            background: white;
            selection-background-color: #1FB6A6;
        }
        QLineEdit:focus, QComboBox:focus, QDateEdit:focus { border: 2px solid #1FB6A6; }
        QDateEdit::drop-down {
            border: none;
            border-left: 1px solid #CBD5E1;
            width: 28px;
            background-color: #EEF2F7;
            border-top-right-radius: 5px;
            border-bottom-right-radius: 5px;
        }
        /* QDateEdit's calendar popup is a whole separate native widget
           (QCalendarWidget) that ignores the rules above - style it
           explicitly, including its Qt-internal navigation bar object
           name, or it falls back to the OS's dark popup like the combo
           boxes did. */
        QCalendarWidget QWidget { background-color: white; alternate-background-color: #F1F5F9; }
        QCalendarWidget QToolButton {
            background-color: white;
            color: #152A4D;
            font-weight: 600;
            border: none;
            border-radius: 6px;
            padding: 4px 8px;
        }
        QCalendarWidget QToolButton:hover { background-color: #F0FDFB; }
        QCalendarWidget QMenu { background-color: white; color: #152A4D; }
        QCalendarWidget QAbstractItemView:enabled {
            background-color: white;
            color: #1E293B;
            selection-background-color: #1FB6A6;
            selection-color: white;
            outline: none;
        }
        QCalendarWidget QAbstractItemView:disabled { color: #CBD5E1; }
        QCalendarWidget #qt_calendar_navigationbar { background-color: #152A4D; }
        /* Give the dropdown button its own visibly distinct region (not
           just a bare arrow) so an editable combo box reads unmistakably
           as "pick from a list", not as a plain text field. */
        QComboBox::drop-down {
            border: none;
            border-left: 1px solid #CBD5E1;
            width: 28px;
            background-color: #EEF2F7;
            border-top-right-radius: 5px;
            border-bottom-right-radius: 5px;
        }
        QComboBox::down-arrow { width: 10px; height: 10px; }
        /* Without this, the popup list falls back to the OS's native
           (dark, on macOS) menu styling, which clashes hard with the
           rest of the app's light theme. */
        QComboBox QAbstractItemView {
            background-color: white;
            color: #1E293B;
            border: 1px solid #CBD5E1;
            border-radius: 8px;
            padding: 4px;
            outline: none;
            selection-background-color: #1FB6A6;
            selection-color: white;
        }
        QComboBox QAbstractItemView::item { padding: 6px 10px; min-height: 22px; }

        QTableWidget {
            background: white;
            border: 1px solid #E7ECF3;
            border-radius: 14px;
            gridline-color: #F1F5F9;
            selection-background-color: #D6F5F0;
            selection-color: #152A4D;
        }
        QHeaderView::section {
            background-color: #152A4D;
            color: white;
            padding: 10px 8px;
            border: none;
            font-weight: 600;
        }
        QTableWidget::item { padding: 6px 4px; }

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
