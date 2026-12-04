// SPDX-License-Identifier: MIT
#pragma once

#include "recurring.h"
#include "rowlistmodel.h"

// Recurring charges and income (Recurring::fromDatabase(), with the user's
// choices): the active expenses (largest per month first), then the income,
// then the inactive ones (stopped, or switched off) and, with showHidden,
// those the user marked "not recurring".
class SALDOCORE_EXPORT RecurringModel : public RowListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY showHiddenChanged)
    // Active expenses, as what they cost in an average month and in a year.
    Q_PROPERTY(double monthlyExpenses READ monthlyExpenses NOTIFY summaryChanged)
    Q_PROPERTY(double yearlyExpenses READ yearlyExpenses NOTIFY summaryChanged)
    Q_PROPERTY(double monthlyIncome READ monthlyIncome NOTIFY summaryChanged)
    Q_PROPERTY(int expenseCount READ expenseCount NOTIFY summaryChanged)
    Q_PROPERTY(int hiddenCount READ hiddenCount NOTIFY summaryChanged)
    // Recent price increases: [{key, name, previousAmount, amount, change}].
    Q_PROPERTY(QVariantList increases READ increases NOTIFY summaryChanged)

public:
    explicit RecurringModel(QObject *parent = nullptr);

    bool showHidden() const;
    void setShowHidden(bool show);
    double monthlyExpenses() const;
    double yearlyExpenses() const;
    double monthlyIncome() const;
    int expenseCount() const;
    int hiddenCount() const;
    QVariantList increases() const;

    // false: "this is not recurring" (kept when the cache is cleared);
    // true: undo it.
    Q_INVOKABLE void setRecurring(const QString &key, bool recurring);
    // The "active" switch; what the dates say clears the choice (one switched
    // on by hand would never stop otherwise).
    Q_INVOKABLE void setActive(const QString &key, bool active);

Q_SIGNALS:
    void showHiddenChanged();

protected:
    QList<QVariantMap> fetchRows() override;

private:
    bool m_showHidden = false;
    double m_monthlyExpenses = 0;
    double m_monthlyIncome = 0;
    int m_expenseCount = 0;
    int m_hiddenCount = 0;
    QVariantList m_increases;
    // Per key, from the last load: active by the dates alone, and the last charge.
    QHash<QString, std::pair<bool, QDate>> m_byDates;
};
