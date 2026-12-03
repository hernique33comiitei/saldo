// SPDX-License-Identifier: MIT
#include "categoryspendmodel.h"

#include "cardbills.h"
#include "categories.h"
#include "database.h"

#include <KLocalizedString>

#include <QSqlQuery>

using namespace Qt::StringLiterals;

CategorySpendModel::CategorySpendModel(QObject *parent)
    : RowListModel({"category", "name", "amount", "ratio", "iconName", "previousAmount", "change"}, parent)
{
}

QString CategorySpendModel::month() const
{
    return m_month;
}

void CategorySpendModel::setMonth(const QString &month)
{
    if (m_month != month) {
        m_month = month;
        Q_EMIT monthChanged();
        scheduleReload();
    }
}

int CategorySpendModel::maximumCategories() const
{
    return m_maximumCategories;
}

void CategorySpendModel::setMaximumCategories(int maximum)
{
    maximum = qMax(1, maximum);
    if (m_maximumCategories != maximum) {
        m_maximumCategories = maximum;
        Q_EMIT monthChanged();
        scheduleReload();
    }
}

double CategorySpendModel::total() const
{
    return m_total;
}

namespace
{
struct Spent {
    QString category; // Pluggy's English description
    QString translated;
    double amount = 0;
};

// What each category spent in `month` ("yyyy-MM"), up to `until` when given,
// largest first.
QList<Spent> spentByCategory(const QString &month, const QDate &until = QDate())
{
    // Like the statement, without the cards' installments to come.
    const CardBillFilter future = allFutureInstallmentsFilter();
    QSqlQuery q(Database::connection());
    q.prepare(u"SELECT t.category,"
              " (SELECT c.description_translated FROM categories c WHERE c.description = t.category LIMIT 1),"
              " SUM(-t.normalized_amount) AS spent"
              " FROM transactions t JOIN accounts a ON a.id = t.account_id"
              // Card refunds (money into a card) lower their category's total.
              " WHERE (t.normalized_amount < 0 OR a.type = 'CREDIT') AND substr(t.date, 1, 7) = ?"_s
              + (until.isValid() ? u" AND t.date <= ?"_s : QString()) + u" AND "_s + Database::countedSql() + u" AND NOT "_s + future.where
              + u" GROUP BY t.category HAVING spent > 0.005 ORDER BY spent DESC"_s);
    q.addBindValue(month);
    if (until.isValid()) {
        q.addBindValue(until.toString(Qt::ISODate));
    }
    for (const QVariant &value : future.values) {
        q.addBindValue(value);
    }
    q.exec();
    QList<Spent> list;
    while (q.next()) {
        list.append({q.value(0).toString(), q.value(1).toString(), q.value(2).toDouble()});
    }
    return list;
}
}

QList<QVariantMap> CategorySpendModel::fetchRows()
{
    const QDate first = QDate::fromString((m_month.isEmpty() ? QDate::currentDate().toString(u"yyyy-MM"_s) : m_month) + u"-01"_s, Qt::ISODate);
    const QList<Spent> spent = spentByCategory(first.toString(u"yyyy-MM"_s));
    // The current month so far against the month before up to the same day:
    // against a whole month, every category read "−70%" early in the month.
    const QDate today = QDate::currentDate();
    const QDate before = first.addMonths(-1);
    const bool current = first.year() == today.year() && first.month() == today.month();
    const QDate until = current ? before.addDays(std::min(today.day(), before.daysInMonth()) - 1) : QDate();
    QHash<QString, double> previous;
    for (const Spent &entry : spentByCategory(before.toString(u"yyyy-MM"_s), until)) {
        previous.insert(entry.category, entry.amount);
    }

    struct Entry {
        QString category; // empty for "Other"
        QString name;
        QString icon;
        double amount;
        double previous;
    };
    QList<Entry> entries;
    m_total = 0;
    for (const Spent &entry : spent) {
        m_total += entry.amount;
        entries.append({entry.category,
                        Categories::displayName(entry.category, entry.translated),
                        Categories::iconName(entry.category),
                        entry.amount,
                        previous.value(entry.category)});
    }

    if (entries.size() > m_maximumCategories) {
        double rest = 0;
        double restBefore = 0;
        for (qsizetype i = m_maximumCategories - 1; i < entries.size(); ++i) {
            rest += entries.at(i).amount;
            restBefore += entries.at(i).previous;
        }
        entries.resize(m_maximumCategories - 1);
        entries.append({QString(), i18nc("all other expense categories", "Other"), u"tag-symbolic"_s, rest, restBefore});
    }

    QList<QVariantMap> rows;
    for (const Entry &entry : std::as_const(entries)) {
        rows.append(QVariantMap{
            {u"category"_s, entry.category},
            {u"name"_s, entry.name},
            {u"amount"_s, entry.amount},
            {u"ratio"_s, m_total > 0 ? entry.amount / m_total : 0.0},
            {u"iconName"_s, entry.icon},
            {u"previousAmount"_s, entry.previous},
            // Against the month before; null when nothing was spent then.
            {u"change"_s, entry.previous > 0.005 ? QVariant((entry.amount - entry.previous) / entry.previous) : QVariant()},
        });
    }
    return rows;
}
