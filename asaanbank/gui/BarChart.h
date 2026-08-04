// A small, hand-painted vertical bar chart - no charting library needed,
// same "no external assets" approach as BalanceCard/IconTile. Each entry
// draws one bar (e.g. a category total) or several side-by-side bars
// (e.g. deposits vs withdrawals for one day), with a bold value label
// above and an axis label below - the "Expense Breakdown" look real
// spending-report screens use.
#pragma once
#include <QWidget>
#include <QString>
#include <QColor>
#include <vector>

struct BarChartEntry {
    QString axisLabel;                 // shown below the bar(s), e.g. "Mon" or "Food"
    std::vector<double> values;        // 1 value = single bar, 2+ = side-by-side bars
    std::vector<QColor> colors;        // matching `values`
    std::vector<QString> valueLabels;  // text above each bar, e.g. "Rs. 500"; empty entries are skipped
};

class BarChart : public QWidget {
    Q_OBJECT
public:
    explicit BarChart(QWidget* parent = nullptr);
    void setEntries(const std::vector<BarChartEntry>& entries);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::vector<BarChartEntry> entries;
};
