#include "BarChart.h"
#include <QPainter>
#include <QPainterPath>
#include <QFont>
#include <algorithm>
#include <cmath>

BarChart::BarChart(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(200);
}

void BarChart::setEntries(const std::vector<BarChartEntry>& e) {
    entries = e;
    update();
}

namespace {

// Rounds `raw` up to a "nice" number (1/2/5 x a power of ten) so the
// y-axis reads in round numbers (e.g. 20k) instead of an arbitrary max.
double niceAxisMax(double raw) {
    if (raw <= 0.0) return 1.0;
    double magnitude = std::pow(10.0, std::floor(std::log10(raw)));
    double normalized = raw / magnitude;
    double niceNormalized = normalized <= 1 ? 1 : normalized <= 2 ? 2 : normalized <= 5 ? 5 : 10;
    return niceNormalized * magnitude;
}

// Compact axis label: 15000 -> "15k", 500 -> "500".
QString formatAxisValue(double value) {
    if (value >= 1000.0) return QString::number(value / 1000.0, 'g', 3) + "k";
    return QString::number(static_cast<qlonglong>(value));
}

} // namespace

void BarChart::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    if (entries.empty()) {
        painter.setPen(QColor("#94A3B8"));
        painter.drawText(rect(), Qt::AlignCenter, "No data yet");
        return;
    }

    double rawMax = 0.0;
    for (const auto& e : entries)
        for (double v : e.values) rawMax = std::max(rawMax, v);
    double axisMax = niceAxisMax(rawMax);

    const int labelSpace = 22; // axis-label strip at the bottom (day names)
    const int topPad = 14;     // headroom so the tallest bar isn't flush with the top edge
    const int axisWidth = 40;  // left strip for y-axis value labels
    const int chartBottom = height() - labelSpace;
    const int chartHeight = std::max(10, chartBottom - topPad);
    const int chartLeft = axisWidth;
    const int chartRight = width();

    // Y-axis: 5 gridlines from 0 to axisMax, so deposits/withdrawals can be
    // read against a scale instead of just compared bar-to-bar.
    QFont axisFont = painter.font();
    axisFont.setPixelSize(10);
    painter.setFont(axisFont);
    for (int i = 0; i <= 4; i++) {
        double fraction = i / 4.0;
        int y = chartBottom - static_cast<int>(fraction * chartHeight);
        painter.setPen(QPen(QColor("#EEF2F7"), 1));
        painter.drawLine(chartLeft, y, chartRight, y);
        painter.setPen(QColor("#94A3B8"));
        painter.drawText(QRectF(0, y - 8, axisWidth - 8, 16), Qt::AlignRight | Qt::AlignVCenter,
                          formatAxisValue(axisMax * fraction));
    }

    const int plotWidth = chartRight - chartLeft;
    const int slotWidth = plotWidth / static_cast<int>(entries.size());
    const int slotPad = 8;

    QFont dayFont = painter.font();
    dayFont.setPixelSize(11);
    QFont valueFont = painter.font();
    valueFont.setPixelSize(11);
    valueFont.setBold(true);

    for (size_t i = 0; i < entries.size(); i++) {
        const BarChartEntry& e = entries[i];
        int slotX = chartLeft + static_cast<int>(i) * slotWidth;
        int usableWidth = slotWidth - 2 * slotPad;
        int barCount = std::max(1, static_cast<int>(e.values.size()));
        int gap = barCount > 1 ? 6 : 0;
        int barWidth = std::max(6, (usableWidth - gap * (barCount - 1)) / barCount);
        int groupWidth = barWidth * barCount + gap * (barCount - 1);
        int startX = slotX + (slotWidth - groupWidth) / 2;

        for (int b = 0; b < barCount; b++) {
            double v = b < static_cast<int>(e.values.size()) ? e.values[b] : 0.0;
            int barHeight = v > 0.0 ? std::max(4, static_cast<int>((v / axisMax) * chartHeight)) : 0;
            int barX = startX + b * (barWidth + gap);
            int barY = chartBottom - barHeight;

            if (barHeight > 0) {
                QColor color = b < static_cast<int>(e.colors.size()) ? e.colors[b] : QColor("#1FB6A6");
                QPainterPath path;
                path.addRoundedRect(QRectF(barX, barY, barWidth, barHeight), 5, 5);
                painter.fillPath(path, color);
            }

            if (b < static_cast<int>(e.valueLabels.size()) && !e.valueLabels[b].isEmpty()) {
                painter.setPen(QColor("#152A4D"));
                painter.setFont(valueFont);
                painter.drawText(QRectF(barX - 16, barY - 22, barWidth + 32, 18),
                                  Qt::AlignHCenter | Qt::AlignBottom, e.valueLabels[b]);
            }
        }

        painter.setPen(QColor("#64748B"));
        painter.setFont(dayFont);
        painter.drawText(QRectF(slotX, chartBottom + 4, slotWidth, labelSpace - 4),
                          Qt::AlignHCenter | Qt::AlignTop, e.axisLabel);
    }
}
