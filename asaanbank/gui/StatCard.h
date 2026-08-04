// A small colored "stat" panel - a rounded card in a flat accent color
// with a pill-shaped eyebrow label and a big bold number underneath, the
// headline-metric pattern modern fintech dashboards use (e.g. "Monthly
// Income" / "Total Balance"). Plain QSS on a QFrame is enough here since
// the background is a flat color, not a gradient.
#pragma once
#include <QFrame>
#include <QLabel>
#include <QColor>
#include <QString>

namespace StatCard {
    // Builds the card. If valueLabelOut is non-null, it's pointed at the
    // QLabel showing `value`, so the caller can update the number later
    // (e.g. from refresh()) without rebuilding the whole card.
    QFrame* make(const QString& pillText, const QString& value, const QColor& bg, const QColor& fg,
                 QLabel** valueLabelOut = nullptr);
}
