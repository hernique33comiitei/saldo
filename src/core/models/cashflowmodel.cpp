// SPDX-License-Identifier: MIT
#include "cashflowmodel.h"

#include "cardbills.h"
#include "categories.h"
#include "database.h"
#include "money.h"

#include <QSqlQuery>

using namespace Qt::StringLiterals;

CashflowModel::CashflowModel(QObject *parent)
    : RowListModel({"month", "label", "monthLabel", "income", "expense", "net"}, parent)
{
}

int CashflowModel::months() const
{
    return m_months;
}

void CashflowModel::setMonths(int months)
{
    months = qBound(1, months, 24);
    if (m_months != months) {
        m_months = months;
        Q_EMIT monthsChanged();
        scheduleReload();
    }
}

QString CashflowModel::endMonth() const
{
    return m_endMonth;
}

void CashflowModel::setEndMonth(const QString &month)
{
    if (m_endMonth != month) {
        m_endMonth = month;
        Q_EMIT monthsChanged();
        scheduleReload();
    }
}

double CashflowModel::maxValue() const
{
    return m_maxValue;
}

double CashflowModel::endIncome() const
{
    return m_endIncome;
}

double CashflowModel::endExpense() const
{
    return m_endExpense;
}

double CashflowModel::endSavingsRate() const
{
    return m_endIncome > 0.005 ? (m_endIncome - m_endExpense) / m_endIncome : 0.0;
}

double CashflowModel::endPaceProjection() const
{
    return m_endPaceProjection;
}

QDate CashflowModel::endPaceUntil() const
{
    return m_endPaceUntil;
}

double CashflowModel::paceProjection(double spentSoFar, const QDate &today)
{
    if (!today.isValid() || today.day() < paceFromDay) {
        return 0.0;
    }
    return spentSoFar / today.day() * today.daysInMonth();
}

QList<QVariantMap> CashflowModel::fetchRows()
{
    QDate thisMonth = QDate::fromString(m_endMonth + u"-01"_s, Qt::ISODate);
    if (!thisMonth.isValid()) {
        thisMonth = QDate(QDate::currentDate().year(), QDate::currentDate().month(), 1);
    }
    const QDate first = thisMonth.addMonths(-(m_months - 1));

    // Like the statement, without the cards' installments to come: dated in
    // the months they fall on, the current month counted one that is only on
    // the bill after the open one.
    QHash<QString, std::pair<double, double>> sums;
    const CardBillFilter future = allFutureInstallmentsFilter();
    QSqlQuery q(Database::connection());
    q.prepare(u"SELECT substr(t.date, 1, 7) AS month, "_s + Database::incomeSql() + u", "_s + Database::expenseSql()
              + u" FROM transactions t JOIN accounts a ON a.id = t.account_id WHERE t.date >= ? AND t.date < ? AND "_s
              + Database::countedSql() + u" AND NOT "_s + future.where + u" GROUP BY month"_s);
    q.addBindValue(first.toString(Qt::ISODate));
    q.addBindValue(thisMonth.addMonths(1).toString(Qt::ISODate));
    for (const QVariant &value : future.values) {
        q.addBindValue(value);
    }
    q.exec();
    while (q.next()) {
        sums.insert(q.value(0).toString(), {q.value(1).toDouble(), q.value(2).toDouble()});
    }

    // The pace: what went out up to today (not what is dated later this month).
    const QDate today = QDate::currentDate();
    m_endPaceProjection = 0;
    m_endPaceUntil = QDate();
    if (thisMonth.year() == today.year() && thisMonth.month() == today.month() && today.day() >= paceFromDay) {
        q.prepare(u"SELECT "_s + Database::expenseSql() + u" FROM transactions t JOIN accounts a ON a.id = t.account_id"
                  " WHERE t.date >= ? AND t.date <= ? AND "_s + Database::countedSql() + u" AND NOT "_s + future.where);
        q.addBindValue(thisMonth.toString(Qt::ISODate));
        q.addBindValue(today.toString(Qt::ISODate));
        for (const QVariant &value : future.values) {
            q.addBindValue(value);
        }
        if (q.exec() && q.next()) {
            m_endPaceProjection = paceProjection(q.value(0).toDouble(), today);
            m_endPaceUntil = QDate(today.year(), today.month(), today.daysInMonth());
        }
    }

    QList<QVariantMap> rows;
    m_maxValue = 0;
    for (QDate month = first; month <= thisMonth; month = month.addMonths(1)) {
        const QString key = month.toString(u"yyyy-MM"_s);
        const auto [income, expense] = sums.value(key, {0.0, 0.0});
        m_maxValue = std::max({m_maxValue, income, expense});
        m_endIncome = income;
        m_endExpense = expense;
        rows.append(QVariantMap{
            {u"month"_s, key},
            {u"label"_s, MoneyFormat::shortMonthLabel(month)},
            {u"monthLabel"_s, MoneyFormat::monthLabel(month)},
            {u"income"_s, income},
            {u"expense"_s, expense},
            {u"net"_s, income - expense},
        });
    }
    return rows;
}
