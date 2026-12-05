// SPDX-License-Identifier: MIT
#pragma once

#include "saldocore_export.h"

#include <QDate>
#include <QList>
#include <QString>
#include <QVariantList>

// What a credit card has to be paid, as opposed to how much of its limit is
// used. Pluggy's account "balance" for a card is the whole outstanding debt
// (future installments included); its creditData dates are those of the LAST
// CLOSED bill. The bill that is still open is not a /bills object yet: it is
// made of the card transactions that have no billId (Pluggy marks them
// PENDING), including installments that keep the original purchase date. Some
// cards also list every installment still to come without a billId: only the
// next installment of each purchase is on the open bill, the others are
// futureInstallments.
struct CardBill {
    // Open bill (current cycle, not closed yet).
    bool known = false; // false when the institution gives neither bills nor billIds
    double open = 0;
    double futureInstallments = 0; // installments listed for the bills after the open one
    QDate openClosing; // estimated: last closing + 1 month
    QDate openDue; // estimated: last due date + 1 month

    // Last closed bill, and what is still to pay on it while it is not due.
    double lastTotal = 0;
    double previousTotal = 0; // the bill before it, 0 when there is none
    QDate lastClosing;
    QDate lastDue;
    double lastUnpaid = 0; // last bill minus the money paid into the card since it closed
    double closedToPay = 0; // lastUnpaid while lastDue >= today, else 0

    bool lastPaid() const
    {
        return lastTotal > 0.005 && lastUnpaid < 0.005;
    }
    // Due date passed and no payment covering the bill showed up (yet: a
    // payment made on the due date only reaches Pluggy on the next refresh).
    // Not added to toPay(), so a payment Pluggy never lists cannot inflate it.
    bool lastOverdue() const
    {
        return lastUnpaid >= 0.005 && lastDue.isValid() && lastDue < QDate::currentDate();
    }

    double toPay() const
    {
        return open + closedToPay;
    }
    QDate nextDue() const
    {
        return closedToPay > 0.005 ? lastDue : openDue;
    }
};

// creditCloseDate/creditDueDate: the card's creditData dates, used when the
// institution has no bill history.
SALDOCORE_EXPORT CardBill computeCardBill(const QString &accountId, const QDate &creditCloseDate, const QDate &creditDueDate);

// An SQL condition on transactions (alias t) and its bind values.
struct CardBillFilter {
    QString where;
    QVariantList values;
};
// The rows of the card's open bill and its installments to come: the ones
// computeCardBill() sums (which also leaves internal movements out). Without
// bills, billIds or a closing date they match nothing.
SALDOCORE_EXPORT CardBillFilter openBillFilter(const QString &accountId, const QDate &creditCloseDate);
SALDOCORE_EXPORT CardBillFilter futureInstallmentsFilter(const QString &accountId, const QDate &creditCloseDate);
// The installments to come of every card (or of `accountId` alone, when given):
// the rows futureInstallmentsFilter() lists under the card. The statement and
// every month total leave them out until their bill opens; dated months ahead,
// they sat at the statement's top. "0" (false) when no card has any; never
// NULL, so callers can negate it.
SALDOCORE_EXPORT CardBillFilter allFutureInstallmentsFilter(const QString &accountId = QString());

// futureInstallments split by the bill each installment falls on: the bill
// `offset` months after the open one, whose due date is openDue + offset
// months (installment N of a purchase whose installment K is open falls
// N - K bills later).
struct FutureBill {
    int offset = 0;
    QDate due;
    double amount = 0;
    int count = 0;
};
SALDOCORE_EXPORT QList<FutureBill> futureInstallmentsByBill(const QString &accountId, const QDate &creditCloseDate, const QDate &openDue);

// Date from which a sync must re-read the card's transactions: a week before the
// last bill's closing, so the whole open bill. Some institutions do not share
// the open bill's purchases as they happen (in Nov 2026 Pluggy had none of
// PicPay's for three weeks while the limit used grew); when they show up later
// with their purchase dates, a window of the last few days would miss them.
// Earlier still when a pending row is older (installments to come are dated on
// the purchase day), so pending rows are reconciled until they post.
// Invalid when neither the bills, creditData nor pending rows give a date.
SALDOCORE_EXPORT QDate cardRereadFrom(const QString &accountId, const QDate &creditCloseDate, const QDate &creditDueDate, const QDate &today);
