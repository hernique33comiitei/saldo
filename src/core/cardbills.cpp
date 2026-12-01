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

// A later installment of a purchase whose earlier installment is still open:
// it belongs to a bill to come, not to the open one. Some cards list every
// installment still to come without a billId (9/10 and 10/10 next to 8/10).
// `openCondition` puts a row (alias u) on the open bill.
QString laterInstallmentSql(const QString &openCondition)
{
    return u"(t.total_installments > 1 AND COALESCE(t.purchase_date, '') <> '' AND t.installment_number >"
           " (SELECT MIN(u.installment_number) FROM transactions u WHERE u.account_id = t.account_id"
           " AND u.purchase_date = t.purchase_date AND u.total_installments = t.total_installments AND %1))"_s.arg(openCondition);
}

struct LastBill {
    bool found = false;
    QDate closing;
    QDate due;
    double total = 0;
};

// The most recent /bills object of the account. Some institutions leave its
// closing date out: it is taken as a week before the due date then.
LastBill lastBill(const QString &accountId)
{
    LastBill bill;
    QSqlQuery q(Database::connection());
    q.prepare(u"SELECT closing_date, due_date, total_amount FROM bills WHERE account_id = ? ORDER BY due_date DESC LIMIT 1"_s);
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
    } else {
        bill.lastClosing = creditCloseDate;
        bill.lastDue = creditDueDate;
    }

    q.prepare(u"SELECT 1 FROM transactions WHERE account_id = ? AND COALESCE(bill_id, '') <> '' LIMIT 1"_s);
    q.addBindValue(accountId);
    const bool usesBillIds = q.exec() && q.next();

    if (hasBills || usesBillIds) {
        // Not on any bill yet = open bill, but only the next installment of
        // each purchase. Payments are internal (excluded); refunds count
        // against it.
        const QString unbilled = u"t.account_id = ? AND COALESCE(t.bill_id, '') = '' AND t.internal = 0 AND "_s;
        const QString later = laterInstallmentSql(u"COALESCE(u.bill_id, '') = ''"_s);
        bill.open = sumSpent(unbilled + u"NOT "_s + later, {accountId});
        bill.futureInstallments = sumSpent(unbilled + later, {accountId});
        bill.known = true;
    } else if (creditCloseDate.isValid()) {
        const QString close = creditCloseDate.toString(Qt::ISODate);
        const QString afterClose = u"t.account_id = ? AND t.date > ? AND t.internal = 0 AND "_s;
        const QString later = laterInstallmentSql(u"u.date > ?"_s);
        bill.open = sumSpent(afterClose + u"NOT "_s + later, {accountId, close, close});
        bill.futureInstallments = sumSpent(afterClose + later, {accountId, close, close});
        bill.known = true;
    }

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
