#include "IconTile.h"
#include <QPixmap>
#include <QPainter>
#include <QFont>

QIcon IconTile::makeCircleIcon(const QString& glyph, const QColor& bg, const QColor& fg, int diameter) {
    // Render at 2x and let Qt downscale, so the icon stays crisp on
    // high-DPI (Retina) displays.
    int px = diameter * 2;
    QPixmap pixmap(px, px);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(bg);
    painter.drawEllipse(0, 0, px, px);

    painter.setPen(fg);
    QFont font = painter.font();
    font.setPixelSize(static_cast<int>(px * 0.42));
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(QRect(0, 0, px, px), Qt::AlignCenter, glyph);

    pixmap.setDevicePixelRatio(2.0);
    return QIcon(pixmap);
}

QToolButton* IconTile::makeActionTile(const QString& glyph, const QString& label, const QColor& iconColor) {
    auto* button = new QToolButton();
    button->setIcon(makeCircleIcon(glyph, iconColor));
    button->setIconSize(QSize(48, 48));
    button->setText(label);
    button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumSize(112, 96);

    // Each tile gets a soft "chip" background tinted from its own icon
    // color (~10% opacity at rest, deeper on hover/press) instead of
    // sitting as a bare circle on white - this is what gives the quick
    // actions grid actual color instead of reading as one flat block.
    const int r = iconColor.red(), g = iconColor.green(), b = iconColor.blue();
    button->setStyleSheet(QString(
        "QToolButton {"
        "  background-color: rgba(%1, %2, %3, 22);"
        "  border: 1px solid rgba(%1, %2, %3, 55);"
        "  border-radius: 16px;"
        "  padding: 12px 8px 10px 8px;"
        "  font-size: 12px;"
        "  font-weight: 600;"
        "  color: #152A4D;"
        "}"
        "QToolButton:hover {"
        "  background-color: rgba(%1, %2, %3, 40);"
        "  border: 1px solid rgba(%1, %2, %3, 100);"
        "}"
        "QToolButton:pressed { background-color: rgba(%1, %2, %3, 60); }"
    ).arg(r).arg(g).arg(b));
    return button;
}
