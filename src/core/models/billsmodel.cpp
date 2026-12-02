// SPDX-License-Identifier: MIT
#include "billsmodel.h"

#include "database.h"
#include "money.h"

#include <QSqlQuery>

using namespace Qt::StringLiterals;

BillsModel::BillsModel(QObject *parent)
    : RowListModel({"billId", "dueDate", "dueLabel", "closingLabel", "monthLabel", "title", "totalAmount", "minimumPayment", "currency", "change"}, parent)
{
}

QString BillsModel::accountId() const
{
    return m_accountId;
}

void BillsModel::setAccountId(const QString &id)
{
    if (m_accountId != id) {
        m_accountId = id;
        Q_EMIT accountIdChanged();
        scheduleReload();
    }
}

double BillsModel::maxValue() const
{
    return m_maxValue;
}

QList<QVariantMap> BillsModel::fetchRows()
{
    QList<QVariantMap> rows;
    m_maxValue = 0;
    if (m_accountId.isEmpty()) {
        return rows;
    }
    QSqlQuery q(Database::connection());
    q.prepare(u"SELECT id, due_date, closing_date, total_amount, minimum_payment, currency FROM bills WHERE account_id = ? ORDER BY due_date DESC LIMIT 24"_s);
    q.addBindValue(m_accountId);
    q.exec();
    while (q.next()) {
        const QDate due = QDate::fromString(q.value(1).toString(), Qt::ISODate);
        const QDate closing = QDate::fromString(q.value(2).toString(), Qt::ISODate);
        const double total = q.value(3).toDouble();
        m_maxValue = std::max(m_maxValue, total);
        rows.append(QVariantMap{
            {u"billId"_s, q.value(0)},
            {u"dueDate"_s, due},
            {u"dueLabel"_s, MoneyFormat::shortDate(due)},
            {u"closingLabel"_s, MoneyFormat::shortDate(closing)},
            {u"monthLabel"_s, due.isValid() ? MoneyFormat::monthLabel(due) : QString()},
            {u"title"_s, due.isValid() ? MoneyFormat::billTitle(due) : QString()},
            {u"totalAmount"_s, total},
            {u"minimumPayment"_s, q.value(4).toDouble()},
            {u"currency"_s, q.value(5)},
        });
    }
    // Against the bill before (the next row): null for the oldest, or when
    // that one was (nearly) zero.
    for (qsizetype i = 0; i < rows.size(); ++i) {
        const double previous = i + 1 < rows.size() ? rows.at(i + 1).value(u"totalAmount"_s).toDouble() : 0.0;
        rows[i].insert(u"change"_s, previous >= 1 ? QVariant(rows.at(i).value(u"totalAmount"_s).toDouble() / previous - 1) : QVariant());
    }
    return rows;
}
