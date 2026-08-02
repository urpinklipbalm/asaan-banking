#pragma once
#include <QDialog>
#include <QLineEdit>

class PinResetDialog : public QDialog {
    Q_OBJECT
public:
    explicit PinResetDialog(QWidget* parent = nullptr);

    static bool getNewPin(QWidget* parent, QString& outPin);

private:
    QLineEdit* pinEdit;
    void onAccept();
    QString pin;
};
