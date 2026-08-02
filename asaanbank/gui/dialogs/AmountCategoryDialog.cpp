#include "AmountCategoryDialog.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QLabel>

AmountCategoryDialog::AmountCategoryDialog(const QString& title, const QString& amountLabel, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(title);
    setMinimumWidth(360);

    amountEdit = new QLineEdit(this);
    amountEdit->setPlaceholderText("e.g. 500.00");
    categoryEdit = new QLineEdit(this);
    categoryEdit->setPlaceholderText("optional - e.g. food, rent, savings");

    auto* form = new QFormLayout();
    form->addRow(amountLabel, amountEdit);
    form->addRow("Category (optional):", categoryEdit);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &AmountCategoryDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void AmountCategoryDialog::onAccept() {
    bool ok = false;
    double value = amountEdit->text().trimmed().toDouble(&ok);
    if (!ok || value <= 0.0) {
        QMessageBox::warning(this, "Invalid amount", "Enter a valid amount greater than 0.");
        return;
    }
    amount = value;
    category = categoryEdit->text().trimmed();
    accept();
}

bool AmountCategoryDialog::getAmountAndCategory(QWidget* parent, const QString& title, const QString& amountLabel,
                                                 double& outAmount, QString& outCategory) {
    AmountCategoryDialog dlg(title, amountLabel, parent);
    if (dlg.exec() != QDialog::Accepted) return false;
    outAmount = dlg.amount;
    outCategory = dlg.category;
    return true;
}
