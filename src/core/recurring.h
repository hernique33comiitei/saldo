// SPDX-License-Identifier: MIT
#pragma once

#include "saldocore_export.h"

#include <QDate>
#include <QHash>
#include <QList>
#include <QString>

// Recurring charges and income (subscriptions, bills, salary) found in the
// counted transactions, as Securo does, adapted:
// - grouped by the other side's CPF/CNPJ when Pluggy has it, by the
//   normalized description otherwise, and by direction (in or out);
//   installments are left out (each purchase would read as a subscription);
// - the rhythm comes from the mean gap between charges, with a minimum of
//   charges per rhythm, and the confidence from how regular the dates (65%;
//   gaps spread by a fifth of the gap count as irregular) and the amounts
//   (35%) are; below 0.40 it is no recurrence;
// - a salary paid in two parts (the 5th and the 20th) is two monthly ones;
// - the next date counts calendar months and keeps the day (the 31st comes
//   back after February); the status, how long since the last charge,
//   unless the user's "active" switch says otherwise (applyChoices()).
namespace Recurring
{
enum class Rhythm {
    Weekly,
    Biweekly,
    Monthly,
    Quarterly,
    Semiannual,
    Annual,
};

enum class Status {
    Active, // last charge at most 1.5 periods ago
    Late, // up to 2.2 periods ago
    Stopped,
};

struct Charge {
    QString id;
    QDate date;
    double amount = 0; // normalized: negative = money going out
    QString name; // merchant, counterparty or description
    QString category;
};

// The counted transactions of one counterparty and direction (groupKey()).
struct Group {
    QString key;
    QList<Charge> charges;
};

struct Recurrence {
    QString key; // the group's, plus "#1"/"#2" for each part of a split one
    QString name; // the latest charge's
    QString category; // the latest charge's
    bool income = false;
    Rhythm rhythm = Rhythm::Monthly;
    double confidence = 0;
    double amount = 0; // the latest charge, signed
    // The price before a recent increase (an expense whose last charges
    // differ from two equal ones before them), signed; 0 when none.
    double previousAmount = 0;
    QDate last;
    QDate next;
    Status status = Status::Active;
    // The status comes from the user's "active" switch (applyChoices()), not
    // from the dates.
    bool chosen = false;
    QList<Charge> charges; // oldest first, one per day
};

// The user's "active" switch for one recurrence, flipped when its last charge
// was `last`. It holds until a newer charge comes: a recurrence switched off
// (it ended) that is charged again is active again by itself.
struct Choice {
    bool active = true;
    QDate last;
};

// Lowercase, no accents, no digits or punctuation: "NETFLIX.COM 12/03" and
// "Netflix.com 15/04" are one group.
SALDOCORE_EXPORT QString normalizedDescription(const QString &description);
// Empty when there is neither a document nor a description to group by.
SALDOCORE_EXPORT QString groupKey(const QString &document, const QString &description, bool income);
SALDOCORE_EXPORT int periodDays(Rhythm rhythm);
// What the rhythm costs in an average month (an annual charge / 12…).
SALDOCORE_EXPORT double monthlyAmount(double amount, Rhythm rhythm);
// The charge after `last`: on `day` (or the month's last day) the rhythm's
// months after the month `last` was due in (a charge of the 31st paid on the
// 1st was late, not moved), or 7/14 days later.
SALDOCORE_EXPORT QDate nextDate(const QDate &last, int day, Rhythm rhythm);
SALDOCORE_EXPORT QList<Recurrence> detect(const QList<Group> &groups, const QDate &today);
// From the cache: the counted transactions of the last 400 days (an annual
// charge needs a year and a bit), installments and card refunds left out.
// All of them: those the user marked "not recurring" are the caller's to hide
// (Database::notRecurringKeys()).
SALDOCORE_EXPORT QList<Recurrence> fromDatabase(const QDate &today);
// The user's choices (by key) over the dates: switched off, a recurrence has
// stopped (and its price increase is no news); switched on while it had
// stopped, it is late. Sets `chosen` where that changed the status.
SALDOCORE_EXPORT void applyChoices(QList<Recurrence> &recurrences, const QHash<QString, Choice> &choices);
// Whether the dates alone make it active (what the switch shows by default).
SALDOCORE_EXPORT bool activeByDates(const Recurrence &recurrence);
}
