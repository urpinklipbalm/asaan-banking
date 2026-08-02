#pragma once
#include <QDialog>
#include <QLineEdit>

class ChangePinDialog : public QDialog {
    Q_OBJECT
public:
    explicit ChangePinDialog(QWidget* parent = nullptr);

    static bool getPins(QWidget* parent, QString& outCurrent, QString& outNewPin, QString& outConfirm);

private:
    QLineEdit* currentEdit;
    QLineEdit* newEdit;
    QLineEdit* confirmEdit;

    void onAccept();
    QString currentPin, newPin, confirmPin;
};
