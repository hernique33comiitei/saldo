// SPDX-License-Identifier: MIT
#include "cardbills.h"

#include "database.h"

#include <QSqlQuery>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
// Moves a past date forward month by month until it is not before `floor`.
QDate rollForward(QDate date, const QDate &floor)
{
    if (!date.isValid()) {
        return date;
    }
    for (int i = 0; i < 24 && date < floor; ++i) {
        date = date.addMonths(1);
    }
    return date;
}

double sumSpent(const QString &where, const QVariantList &values)
{
    QSqlQuery q(Database::connection());
    q.prepare(u"SELECT COALESCE(-SUM(t.normalized_amount), 0) FROM transactions t WHERE "_s + where);
    for (const QVariant &value : values) {
        q.addBindValue(value);
    }
    return q.exec() && q.next() ? q.value(0).toDouble() : 0.0;
}

// The installment of the row's purchase that is on the open bill (the lowest
// one there). `openCondition` puts a row (alias u) on the open bill.
QString openInstallmentSql(const QString &openCondition)
{
    return u"(SELECT MIN(u.installment_number) FROM transactions u WHERE u.account_id = t.account_id"
           " AND u.purchase_date = t.purchase_date AND u.total_installments = t.total_installments AND %1)"_s.arg(openCondition);
}

// A later installment of a purchase whose earlier installment is still open:
// it belongs to a bill to come, not to the open one. Some cards list every
// installment still to come without a billId (9/10 and 10/10 next to 8/10).
QString laterInstallmentSql(const QString &openCondition)
{
    return u"(t.total_installments > 1 AND COALESCE(t.purchase_date, '') <> '' AND t.installment_number > %1)"_s.arg(openInstallmentSql(openCondition));
}

// How a card's open bill is told apart. With bills or billIds: the rows on no
// bill. Otherwise: the rows after the creditData closing date.
struct OpenRule {
    bool known = false; // false when the institution gives neither
    QString rows; // alias t
    QVariantList rowValues;
    QString inner; // the same for alias u (openInstallmentSql)
    QVariantList innerValues;
};

OpenRule openRule(const QString &accountId, const QDate &creditCloseDate)
{
    OpenRule rule;
    QSqlQuery q(Database::connection());
    q.prepare(u"SELECT EXISTS (SELECT 1 FROM bills WHERE account_id = ?)"
              " OR EXISTS (SELECT 1 FROM transactions WHERE account_id = ? AND COALESCE(bill_id, '') <> '')"_s);
    q.addBindValue(accountId);
    q.addBindValue(accountId);
    if (q.exec() && q.next() && q.value(0).toBool()) {
        rule.known = true;
        rule.rows = u"t.account_id = ? AND COALESCE(t.bill_id, '') = ''"_s;
        rule.rowValues = {accountId};
        rule.inner = u"COALESCE(u.bill_id, '') = ''"_s;
    } else if (creditCloseDate.isValid()) {
        const QString close = creditCloseDate.toString(Qt::ISODate);
        rule.known = true;
        rule.rows = u"t.account_id = ? AND t.date > ?"_s;
        rule.rowValues = {accountId, close};
        rule.inner = u"u.date > ?"_s;
        rule.innerValues = {close};
    }
    return rule;
}

// The rows futureInstallmentsFilter() matches (`rule.rows AND
// laterInstallmentSql(rule.inner)`) as a value that is never NULL, 1 or 0, so
// callers can OR several cards and negate them (a NULL, from a row with no
// installment numbers, would hide the row). A CASE, evaluated lazily: the
// subquery runs only for the card's own installment rows. Inside an
// expression, SQLite before 3.51 (the APK's 3.50, Debian 13's 3.46)
// evaluated both sides of an AND, running the subquery for every row of the
// period, each time over the card's rows: the overview's cash flow took 14 s
// on a phone with 3,500 transactions (#30). Binds rowValues, then
// innerValues.
QString futureInstallmentValueSql(const OpenRule &rule)
{
    return u"(CASE WHEN %1 AND t.total_installments > 1 AND COALESCE(t.purchase_date, '') <> ''"
           " THEN COALESCE(t.installment_number > %2, 0) ELSE 0 END)"_s.arg(rule.rows, openInstallmentSql(rule.inner));
}

struct LastBill {
    bool found = false;
    QDate closing;
    QDate due;
    double total = 0;
    double previousTotal = 0;
};

// The most recent /bills object of the account. Some institutions leave its
// closing date out: it is taken as a week before the due date then.
LastBill lastBill(const QString &accountId)
{
    LastBill bill;
    QSqlQuery q(Database::connection());
    q.prepare(u"SELECT closing_date, due_date, total_amount FROM bills WHERE account_id = ? ORDER BY due_date DESC LIMIT 2"_s);
    q.addBindValue(accountId);
    if (!q.exec() || !q.next()) {
        return bill;
    }
    bill.found = true;
    bill.due = QDate::fromString(q.value(1).toString(), Qt::ISODate);
    bill.closing = QDate::fromString(q.value(0).toString(), Qt::ISODate);
    if (!bill.closing.isValid() && bill.due.isValid()) {
        bill.closing = bill.due.addDays(-7);
    }
    bill.total = q.value(2).toDouble();
    if (q.next()) {
        bill.previousTotal = q.value(2).toDouble();
    }
    return bill;
}
}

CardBill computeCardBill(const QString &accountId, const QDate &creditCloseDate, const QDate &creditDueDate)
{
    CardBill bill;
    const QDate today = QDate::currentDate();
    QSqlQuery q(Database::connection());

    const LastBill last = lastBill(accountId);
    const bool hasBills = last.found;
    if (hasBills) {
        bill.lastDue = last.due;
        bill.lastClosing = last.closing;
        bill.lastTotal = last.total;
        bill.previousTotal = last.previousTotal;
    } else {
        bill.lastClosing = creditCloseDate;
        bill.lastDue = creditDueDate;
    }

    // Not on any bill yet = open bill, but only the next installment of each
    // purchase. Payments are internal (excluded); refunds count against it.
    const CardBillFilter open = openBillFilter(accountId, creditCloseDate);
    const CardBillFilter future = futureInstallmentsFilter(accountId, creditCloseDate);
    bill.known = open.where != "0"_L1;
    bill.open = sumSpent(open.where + u" AND t.internal = 0"_s, open.values);
    bill.futureInstallments = sumSpent(future.where + u" AND t.internal = 0"_s, future.values);

    bill.openClosing = rollForward(bill.lastClosing.isValid() ? bill.lastClosing.addMonths(1) : QDate(), today);
    bill.openDue = rollForward(bill.lastDue.isValid() ? bill.lastDue.addMonths(1) : QDate(), bill.openClosing.isValid() ? bill.openClosing : today);

    // Money paid into the card since the last bill closed (payments, and
    // refunds, which also lower what is owed) against that bill's total.
    if (hasBills && bill.lastTotal > 0.005) {
        q.prepare(u"SELECT COALESCE(SUM(normalized_amount), 0) FROM transactions WHERE account_id = ? AND normalized_amount > 0 AND date >= ?"_s);
        q.addBindValue(accountId);
        q.addBindValue(bill.lastClosing.isValid() ? bill.lastClosing.toString(Qt::ISODate) : bill.lastDue.addDays(-10).toString(Qt::ISODate));
        const double paid = q.exec() && q.next() ? q.value(0).toDouble() : 0.0;
        bill.lastUnpaid = bill.lastTotal - paid >= 0.01 ? bill.lastTotal - paid : 0.0;
        if (bill.lastDue.isValid() && bill.lastDue >= today) {
            bill.closedToPay = bill.lastUnpaid;
        }
    }
    bill.open = std::max(0.0, bill.open);
    bill.futureInstallments = std::max(0.0, bill.futureInstallments);
    return bill;
}

CardBillFilter openBillFilter(const QString &accountId, const QDate &creditCloseDate)
{
    const OpenRule rule = openRule(accountId, creditCloseDate);
    if (!rule.known) {
        return {u"0"_s, {}};
    }
    return {rule.rows + u" AND NOT "_s + laterInstallmentSql(rule.inner), rule.rowValues + rule.innerValues};
}

CardBillFilter futureInstallmentsFilter(const QString &accountId, const QDate &creditCloseDate)
{
    const OpenRule rule = openRule(accountId, creditCloseDate);
    if (!rule.known) {
        return {u"0"_s, {}};
    }
    return {rule.rows + u" AND "_s + laterInstallmentSql(rule.inner), rule.rowValues + rule.innerValues};
}

CardBillFilter allFutureInstallmentsFilter(const QString &accountId)
{
    QSqlQuery q(Database::connection());
    q.prepare(u"SELECT id, close_date FROM accounts WHERE type = 'CREDIT' AND (COALESCE(?, '') = '' OR id = ?)"_s);
    q.addBindValue(accountId);
    q.addBindValue(accountId);
    QStringList clauses;
    QVariantList values;
    if (q.exec()) {
        while (q.next()) {
            const OpenRule rule = openRule(q.value(0).toString(), QDate::fromString(q.value(1).toString(), Qt::ISODate));
            if (rule.known) {
                clauses << futureInstallmentValueSql(rule);
                values << rule.rowValues << rule.innerValues;
            }
        }
    }
    if (clauses.isEmpty()) {
        return {u"0"_s, {}};
    }
    return {u"("_s + clauses.join(u" OR "_s) + u")"_s, values};
}

QList<FutureBill> futureInstallmentsByBill(const QString &accountId, const QDate &creditCloseDate, const QDate &openDue)
{
    QList<FutureBill> bills;
    const OpenRule rule = openRule(accountId, creditCloseDate);
    if (!rule.known) {
        return bills;
    }
    QSqlQuery q(Database::connection());
    q.prepare(u"SELECT t.installment_number - "_s + openInstallmentSql(rule.inner)
              + u" AS bill_offset, COALESCE(-SUM(t.normalized_amount), 0), COUNT(*) FROM transactions t WHERE "_s + rule.rows
              + u" AND t.internal = 0 AND "_s + laterInstallmentSql(rule.inner) + u" GROUP BY bill_offset ORDER BY bill_offset"_s);
    for (const QVariantList &values : {rule.innerValues, rule.rowValues, rule.innerValues}) {
        for (const QVariant &value : values) {
            q.addBindValue(value);
        }
    }
    if (!q.exec()) {
        return bills;
    }
    while (q.next()) {
        FutureBill bill;
        bill.offset = q.value(0).toInt();
        bill.due = openDue.isValid() ? openDue.addMonths(bill.offset) : QDate();
        bill.amount = q.value(1).toDouble();
        bill.count = q.value(2).toInt();
        if (bill.offset > 0) {
            bills.append(bill);
        }
    }
    return bills;
}

QDate cardRereadFrom(const QString &accountId, const QDate &creditCloseDate, const QDate &creditDueDate, const QDate &today)
{
    QDate closing = lastBill(accountId).closing;
    if (!closing.isValid()) {
        closing = creditCloseDate;
    }
    if (!closing.isValid() && creditDueDate.isValid()) {
        closing = creditDueDate.addDays(-7);
    }
    QDate from;
    if (closing.isValid()) {
        // A week before the closing: purchases made just before it can still
        // land on the next bill. Never more than two months back, in case the
        // bills stopped coming.
        from = std::max(closing.addDays(-7), today.addMonths(-2));
    }

    // Pending rows are read again until they post, however old Pluggy dates
    // them (installments still to come carry the purchase day): one can come
    // back posted under another ID, and the pending copy must not stay behind.
    QSqlQuery q(Database::connection());
    q.prepare(u"SELECT MIN(COALESCE(source_date, date)) FROM transactions WHERE account_id = ? AND status = 'PENDING'"_s);
    q.addBindValue(accountId);
    const QDate oldestPending = q.exec() && q.next() ? QDate::fromString(q.value(0).toString(), Qt::ISODate) : QDate();
    if (oldestPending.isValid() && (!from.isValid() || oldestPending < from)) {
        from = oldestPending;
    }
    return from;
}
