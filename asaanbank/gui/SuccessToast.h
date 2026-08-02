// A small animated "success" popup: a green circle pops in, then a
// checkmark draws itself stroke-by-stroke, then it fades out on its own.
// Shown after a deposit/withdraw/transfer/PIN change/goal update succeeds,
// so the customer gets a clear, satisfying confirmation instead of just
// another modal dialog to dismiss.
#pragma once
#include <QWidget>
#include <QString>

class SuccessToast : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal progress READ progress WRITE setProgress)
    Q_PROPERTY(qreal opacityLevel READ opacityLevel WRITE setOpacityLevel)
public:
    // Fire-and-forget: creates the toast, animates it, and deletes itself
    // when done. Caller doesn't hold on to anything.
    static void show(QWidget* parent, const QString& message);

    qreal progress() const { return m_progress; }
    void setProgress(qreal p) { m_progress = p; update(); }
    qreal opacityLevel() const { return m_opacity; }
    void setOpacityLevel(qreal o) { m_opacity = o; update(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    SuccessToast(const QString& message, QWidget* parent);

    QString message;
    qreal m_progress = 0.0;
    qreal m_opacity = 1.0;
};
