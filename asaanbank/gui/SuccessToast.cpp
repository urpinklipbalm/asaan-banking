#include "SuccessToast.h"
#include "theme.h"
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QTimer>
#include <QFont>
#include <QLineF>
#include <cmath>
#include <algorithm>

SuccessToast::SuccessToast(const QString& msg, QWidget* parent)
    : QWidget(parent, Qt::FramelessWindowHint | Qt::Tool), message(msg) {
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_DeleteOnClose);
    setFixedSize(260, 190);
}

void SuccessToast::show(QWidget* parent, const QString& message) {
    auto* toast = new SuccessToast(message, parent);

    if (parent) {
        QPoint parentTopLeft = parent->mapToGlobal(QPoint(0, 0));
        toast->move(parentTopLeft.x() + parent->width() / 2 - toast->width() / 2,
                     parentTopLeft.y() + parent->height() / 2 - toast->height() / 2);
    }
    toast->QWidget::show();
    toast->raise();

    // Phase 1 (0-650ms): circle pops in, then the checkmark draws itself.
    auto* drawAnim = new QPropertyAnimation(toast, "progress");
    drawAnim->setStartValue(0.0);
    drawAnim->setEndValue(1.0);
    drawAnim->setDuration(650);
    drawAnim->setEasingCurve(QEasingCurve::OutCubic);
    drawAnim->start(QAbstractAnimation::DeleteWhenStopped);

    // Phase 2: hold so it can be read, then fade out and self-close.
    QTimer::singleShot(650 + 750, toast, [toast]() {
        auto* fadeAnim = new QPropertyAnimation(toast, "opacityLevel");
        fadeAnim->setStartValue(1.0);
        fadeAnim->setEndValue(0.0);
        fadeAnim->setDuration(300);
        QObject::connect(fadeAnim, &QPropertyAnimation::finished, toast, &QWidget::close);
        fadeAnim->start(QAbstractAnimation::DeleteWhenStopped);
    });
}

void SuccessToast::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(m_opacity);

    // Card background.
    QRectF cardRect(0, 0, width(), height());
    QPainterPath cardPath;
    cardPath.addRoundedRect(cardRect.adjusted(1, 1, -1, -1), 18, 18);
    painter.fillPath(cardPath, QColor("#FFFFFF"));
    painter.setPen(QPen(QColor(Theme::Border), 1));
    painter.drawPath(cardPath);

    // Circle: eases in during the first half of the animation (a quick
    // "pop" rather than a linear grow).
    double circleT = std::min(1.0, m_progress / 0.5);
    double eased = 1.0 - std::pow(1.0 - circleT, 3); // ease-out cubic
    double radius = 38.0 * eased;

    QPointF center(width() / 2.0, 74);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(Theme::Success));
    painter.drawEllipse(center, radius, radius);

    // Checkmark: draws in stroke-by-stroke during the second half, once
    // the circle is basically fully grown.
    double checkT = std::max(0.0, std::min(1.0, (m_progress - 0.5) / 0.5));
    if (checkT > 0.0 && radius > 28) {
        QPointF p0 = center + QPointF(-15, 2);
        QPointF p1 = center + QPointF(-4, 13);
        QPointF p2 = center + QPointF(19, -13);
        double seg1 = QLineF(p0, p1).length();
        double seg2 = QLineF(p1, p2).length();
        double drawLen = checkT * (seg1 + seg2);

        QPainterPath tick;
        tick.moveTo(p0);
        if (drawLen <= seg1) {
            tick.lineTo(p0 + (p1 - p0) * (drawLen / seg1));
        } else {
            tick.lineTo(p1);
            tick.lineTo(p1 + (p2 - p1) * ((drawLen - seg1) / seg2));
        }
        painter.setPen(QPen(Qt::white, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawPath(tick);
    }

    // Message.
    painter.setPen(QColor(Theme::TextPrimary));
    QFont font = painter.font();
    font.setBold(true);
    font.setPointSize(12);
    painter.setFont(font);
    QRectF textRect(16, 126, width() - 32, 56);
    painter.drawText(textRect, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, message);
}
