#include "AmountCategoryDialog.h"
#include "../Categories.h"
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

    // Editable combo box: pick a standard category from the dropdown, or
    // type a custom one - either way it feeds the same category field the
    // "My Spending" charts group by, so most transactions land in one of
    // the picker's buckets instead of a dozen near-duplicate free-text tags.
    categoryCombo = new QComboBox(this);
    categoryCombo->setEditable(true);
    categoryCombo->addItems(Categories::standard());
    categoryCombo->setCurrentText("general"); // a real default instead of a blank field
    categoryCombo->lineEdit()->setPlaceholderText("pick a category or type your own");

    auto* form = new QFormLayout();
    form->addRow(amountLabel, amountEdit);
    form->addRow("Category (optional):", categoryCombo);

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
    category = categoryCombo->currentText().trimmed();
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
