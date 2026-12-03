// SPDX-License-Identifier: MIT
#pragma once

#include "rowlistmodel.h"

// Income vs. expenses per month for the N months up to endMonth (oldest first).
class SALDOCORE_EXPORT CashflowModel : public RowListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int months READ months WRITE setMonths NOTIFY monthsChanged)
    // "yyyy-MM" of the last month shown; empty = current month
    Q_PROPERTY(QString endMonth READ endMonth WRITE setEndMonth NOTIFY monthsChanged)
    Q_PROPERTY(double maxValue READ maxValue NOTIFY summaryChanged)
    // Totals of endMonth (the last pair of bars).
    Q_PROPERTY(double endIncome READ endIncome NOTIFY summaryChanged)
    Q_PROPERTY(double endExpense READ endExpense NOTIFY summaryChanged)
    // Share of endMonth's income that was not spent (negative: spent more
    // than came in); 0 without income.
    Q_PROPERTY(double endSavingsRate READ endSavingsRate NOTIFY summaryChanged)
    // When endMonth is the current one: its expenses by its last day
    // (endPaceUntil) at the pace so far; 0 before paceFromDay or for another month.
    Q_PROPERTY(double endPaceProjection READ endPaceProjection NOTIFY summaryChanged)
    Q_PROPERTY(QDate endPaceUntil READ endPaceUntil NOTIFY summaryChanged)

public:
    explicit CashflowModel(QObject *parent = nullptr);

    int months() const;
    void setMonths(int months);
    QString endMonth() const;
    void setEndMonth(const QString &month);
    double maxValue() const;
    double endIncome() const;
    double endExpense() const;
    double endSavingsRate() const;
    double endPaceProjection() const;
    QDate endPaceUntil() const;

    // Too few days to tell a pace (a salary or the rent alone would set it).
    static constexpr int paceFromDay = 7;
    // The month's expenses by its last day, spending what was spent up to
    // `today` (its day included) every day; 0 before paceFromDay.
    static double paceProjection(double spentSoFar, const QDate &today);

Q_SIGNALS:
    void monthsChanged();

protected:
    QList<QVariantMap> fetchRows() override;

private:
    int m_months = 6;
    QString m_endMonth;
    double m_maxValue = 0;
    double m_endIncome = 0;
    double m_endExpense = 0;
    double m_endPaceProjection = 0;
    QDate m_endPaceUntil;
};
