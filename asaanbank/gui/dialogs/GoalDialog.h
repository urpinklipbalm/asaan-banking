#pragma once
#include <QDialog>
#include <QLineEdit>

class GoalDialog : public QDialog {
    Q_OBJECT
public:
    explicit GoalDialog(QWidget* parent = nullptr);

    static bool getGoal(QWidget* parent, QString& outName, double& outTarget);

private:
    QLineEdit* nameEdit;
    QLineEdit* targetEdit;

    void onAccept();
    QString name;
    double target = 0.0;
};
