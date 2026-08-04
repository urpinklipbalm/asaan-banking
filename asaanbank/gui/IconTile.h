// A small "colored circle icon + label underneath" clickable tile - the
// action-button pattern used throughout modern fintech apps (Deposit /
// Withdraw / Transfer, each with their own colored icon). Built entirely
// with QPainter (a filled circle + a glyph character) so no external icon
// image files are needed.
#pragma once
#include <QToolButton>
#include <QColor>
#include <QString>

namespace IconTile {
    // Draws a filled circle of `diameter` in `bg`, with `glyph` centered
    // in `fg`, and returns it as a QIcon.
    QIcon makeCircleIcon(const QString& glyph, const QColor& bg, const QColor& fg = Qt::white, int diameter = 52);

    // A ready-to-use QToolButton: icon above label, no border/background
    // of its own (so it sits cleanly on any page), connect its clicked()
    // signal like any button.
    QToolButton* makeActionTile(const QString& glyph, const QString& label, const QColor& iconColor);
}
