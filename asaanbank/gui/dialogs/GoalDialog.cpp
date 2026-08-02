#include "GoalDialog.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QMessageBox>

GoalDialog::GoalDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("Set Savings Goal");
    setMinimumWidth(340);

    nameEdit = new QLineEdit(this);
    nameEdit->setPlaceholderText("e.g. Laptop Fund");
    targetEdit = new QLineEdit(this);
    targetEdit->setPlaceholderText("e.g. 150000");

    auto* form = new QFormLayout();
    form->addRow("Goal name:", nameEdit);
    form->addRow("Target amount:", targetEdit);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &GoalDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void GoalDialog::onAccept() {
    QString n = nameEdit->text().trimmed();
    if (n.isEmpty()) {
        QMessageBox::warning(this, "Missing name", "Enter a name for your savings goal.");
        return;
    }
    bool ok = false;
    double value = targetEdit->text().trimmed().toDouble(&ok);
    if (!ok || value <= 0.0) {
        QMessageBox::warning(this, "Invalid amount", "Enter a target amount greater than 0.");
        return;
    }
    name = n;
    target = value;
    accept();
}

bool GoalDialog::getGoal(QWidget* parent, QString& outName, double& outTarget) {
    GoalDialog dlg(parent);
    if (dlg.exec() != QDialog::Accepted) return false;
    outName = dlg.name;
    outTarget = dlg.target;
    return true;
}
