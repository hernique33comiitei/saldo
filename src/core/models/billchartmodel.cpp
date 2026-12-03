// SPDX-License-Identifier: MIT
#include "billchartmodel.h"

#include "cardbills.h"
#include "database.h"
#include "money.h"

#include <QSqlQuery>

#include <algorithm>
#include <tuple>

using namespace Qt::StringLiterals;

BillChartModel::BillChartModel(QObject *parent)
    : RowListModel({"billId", "label", "title", "dueLabel", "closingLabel", "closed", "open", "total", "isOpen", "change"}, parent)
{
}

QString BillChartModel::accountId() const
{
    return m_accountId;
}

void BillChartModel::setAccountId(const QString &id)
{
    if (m_accountId != id) {
        m_accountId = id;
        Q_EMIT accountIdChanged();
        scheduleReload();
    }
}

int BillChartModel::months() const
{
    return m_months;
}

void BillChartModel::setMonths(int months)
{
    if (m_months != months) {
        m_months = months;
        Q_EMIT accountIdChanged();
        scheduleReload();
    }
}

double BillChartModel::maxValue() const
{
    return m_maxValue;
}

int BillChartModel::closedCount() const
{
    return m_closedCount;
}

QList<QVariantMap> BillChartModel::fetchRows()
{
    QList<QVariantMap> rows;
    m_maxValue = 0;
    m_closedCount = 0;
    if (m_accountId.isEmpty()) {
        return rows;
    }

    // `previous`: the bill before, for the change; none for the open bill,
    // still growing until it closes.
    auto add = [&rows, this](const QVariant &billId, const QDate &due, const QDate &closing, double total, bool open, double previous) {
        const bool compared = !open && previous >= 1;
        m_maxValue = std::max(m_maxValue, total);
        rows.append(QVariantMap{
            {u"billId"_s, billId},
            {u"label"_s, due.isValid() ? MoneyFormat::shortMonthLabel(due) : QString()},
            {u"title"_s, due.isValid() ? MoneyFormat::billTitle(due) : QString()},
            {u"dueLabel"_s, MoneyFormat::shortDate(due)},
            {u"closingLabel"_s, MoneyFormat::shortDate(closing)},
            {u"closed"_s, open ? 0.0 : total},
            {u"open"_s, open ? total : 0.0},
            {u"total"_s, total},
            {u"isOpen"_s, open},
            {u"change"_s, compared ? QVariant(total / previous - 1) : QVariant()},
        });
    };

    QSqlQuery q(Database::connection());
    q.prepare(u"SELECT id, due_date, total_amount, closing_date FROM bills WHERE account_id = ? ORDER BY due_date DESC LIMIT ?"_s);
    q.addBindValue(m_accountId);
    q.addBindValue(m_months + 1); // one more: the first bar's change
    q.exec();
    QList<std::tuple<QVariant, QDate, double, QDate>> closed;
    while (q.next()) {
        closed.prepend({q.value(0), QDate::fromString(q.value(1).toString(), Qt::ISODate), q.value(2).toDouble(),
                        QDate::fromString(q.value(3).toString(), Qt::ISODate)});
    }
    double previous = 0;
    for (qsizetype i = 0; i < closed.size(); ++i) {
        const auto &[id, due, total, closing] = closed.at(i);
        if (closed.size() <= m_months || i > 0) {
            add(id, due, closing, total, false, previous);
            ++m_closedCount;
        }
        previous = total;
    }

    // The open bill, as the card page shows it.
    q.prepare(u"SELECT close_date, due_date FROM accounts WHERE id = ?"_s);
    q.addBindValue(m_accountId);
    if (q.exec() && q.next()) {
        const CardBill bill = computeCardBill(m_accountId,
                                              QDate::fromString(q.value(0).toString(), Qt::ISODate),
                                              QDate::fromString(q.value(1).toString(), Qt::ISODate));
        if (bill.known) {
            add(u"open"_s, bill.openDue, bill.openClosing, bill.open, true, 0);
        }
    }
    return rows;
}
