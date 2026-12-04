// SPDX-License-Identifier: MIT
#include "recurring.h"

#include "categories.h"
#include "database.h"

#include <QHash>
#include <QSqlQuery>

#include <algorithm>
#include <cmath>
#include <optional>

using namespace Qt::StringLiterals;

namespace Recurring
{
namespace
{
// Minimum and maximum mean gap (days) and minimum charges of each rhythm.
struct RhythmRule {
    Rhythm rhythm;
    double minGap;
    double maxGap;
    int minCharges;
};
constexpr RhythmRule RhythmRules[] = {
    {Rhythm::Weekly, 5.5, 8.5, 4},
    {Rhythm::Biweekly, 12, 17, 3},
    {Rhythm::Monthly, 25, 35, 3},
    {Rhythm::Quarterly, 80, 105, 2},
    {Rhythm::Semiannual, 170, 200, 2},
    {Rhythm::Annual, 345, 385, 2},
};
constexpr double MinConfidence = 0.40;
constexpr int LookbackDays = 400;

int months(Rhythm rhythm)
{
    switch (rhythm) {
    case Rhythm::Monthly:
        return 1;
    case Rhythm::Quarterly:
        return 3;
    case Rhythm::Semiannual:
        return 6;
    case Rhythm::Annual:
        return 12;
    case Rhythm::Weekly:
    case Rhythm::Biweekly:
        break;
    }
    return 0;
}

qint64 cents(double amount)
{
    return std::llround(std::abs(amount) * 100);
}

double mean(const QList<double> &values)
{
    double sum = 0;
    for (double v : values) {
        sum += v;
    }
    return values.isEmpty() ? 0 : sum / values.size();
}

double deviation(const QList<double> &values)
{
    const double m = mean(values);
    double squares = 0;
    for (double v : values) {
        squares += (v - m) * (v - m);
    }
    return values.isEmpty() ? 0 : std::sqrt(squares / values.size());
}

// 1 when every amount is the same, down to 0 as they spread (1 − the
// coefficient of variation).
double amountRegularity(const QList<double> &amounts)
{
    const double m = mean(amounts);
    return m <= 0 ? 0 : 1 - std::min(1.0, deviation(amounts) / m);
}

// 1 when the gaps are all the same, 0 when they spread by a fifth of the
// gap (6 days in a month). With the coefficient of variation, purchases on
// any day of each month (a bookstore, a cinema) scored 0.7 and came out as
// recurring; a monthly charge moves by a weekend at most.
double dateRegularity(const QList<double> &gaps)
{
    const double m = mean(gaps);
    return m <= 0 ? 0 : 1 - std::min(1.0, deviation(gaps) / (0.2 * m));
}

// One charge per day: two of the same group on one day (two subscriptions
// of one company) add up.
QList<Charge> byDay(QList<Charge> charges)
{
    std::stable_sort(charges.begin(), charges.end(), [](const Charge &a, const Charge &b) {
        return a.date < b.date;
    });
    QList<Charge> merged;
    for (const Charge &charge : std::as_const(charges)) {
        if (!merged.isEmpty() && merged.last().date == charge.date) {
            merged.last().amount += charge.amount;
            merged.last().id = charge.id;
            merged.last().name = charge.name;
            merged.last().category = charge.category;
        } else {
            merged.append(charge);
        }
    }
    return merged;
}

double meanGap(const QList<Charge> &charges)
{
    return charges.size() < 2 ? 0 : double(charges.first().date.daysTo(charges.last().date)) / (charges.size() - 1);
}

// The day of the month most charges fell on; a tie goes to the most recent
// (walking the charges, not the hash, whose order changes from run to run).
int usualDay(const QList<Charge> &charges)
{
    QHash<int, int> count;
    for (const Charge &charge : charges) {
        ++count[charge.date.day()];
    }
    int best = charges.last().date.day();
    for (auto it = charges.crbegin(); it != charges.crend(); ++it) {
        if (count.value(it->date.day()) > count.value(best)) {
            best = it->date.day();
        }
    }
    return best;
}

// Two parts of one monthly payment (a salary on the 5th and the 20th): the
// days of the month form two tight clusters (each within a week, a week or
// more apart). A biweekly or weekly charge drifts across the month instead.
QList<QList<Charge>> splitByDayOfMonth(const QList<Charge> &charges)
{
    QList<int> days;
    for (const Charge &charge : charges) {
        days.append(charge.date.day());
    }
    std::sort(days.begin(), days.end());
    days.erase(std::unique(days.begin(), days.end()), days.end());
    if (days.size() < 2) {
        return {};
    }
    // The gaps between neighbouring days, around the month (31 → 1).
    struct Gap {
        int after; // index in days
        int size;
    };
    QList<Gap> gaps;
    for (int i = 0; i < days.size(); ++i) {
        const int next = i + 1 < days.size() ? days.at(i + 1) : days.first() + 31;
        gaps.append({i, next - days.at(i)});
    }
    std::sort(gaps.begin(), gaps.end(), [](const Gap &a, const Gap &b) {
        return a.size > b.size;
    });
    if (gaps.at(1).size < 7) {
        return {};
    }
    // The days from just after one cut to the other form the first part.
    const int from = std::min(gaps.at(0).after, gaps.at(1).after) + 1;
    const int to = std::max(gaps.at(0).after, gaps.at(1).after);
    const int span = days.at(to) - days.at(from);
    const int otherSpan = 31 - span - gaps.at(0).size - gaps.at(1).size;
    if (span > 7 || otherSpan > 7) {
        return {};
    }
    QList<Charge> first;
    QList<Charge> second;
    for (const Charge &charge : charges) {
        const int day = charge.date.day();
        (day >= days.at(from) && day <= days.at(to) ? first : second).append(charge);
    }
    // The part with the earlier usual day first, so their keys ("#1", "#2")
    // stay the same as charges come.
    if (usualDay(second) < usualDay(first)) {
        std::swap(first, second);
    }
    return {first, second};
}

std::optional<Recurrence> classify(const QString &key, const QList<Charge> &charges, const QDate &today)
{
    if (charges.size() < 2) {
        return std::nullopt;
    }
    const double gap = meanGap(charges);
    const RhythmRule *rule = nullptr;
    for (const RhythmRule &candidate : RhythmRules) {
        if (gap >= candidate.minGap && gap <= candidate.maxGap) {
            rule = &candidate;
            break;
        }
    }
    if (!rule || charges.size() < rule->minCharges) {
        return std::nullopt;
    }

    QList<double> gaps;
    QList<double> amounts;
    for (int i = 0; i < charges.size(); ++i) {
        amounts.append(std::abs(charges.at(i).amount));
        if (i > 0) {
            gaps.append(charges.at(i - 1).date.daysTo(charges.at(i).date));
        }
    }
    const double confidence = 0.65 * dateRegularity(gaps) + 0.35 * amountRegularity(amounts);
    if (confidence < MinConfidence) {
        return std::nullopt;
    }

    Recurrence r;
    r.key = key;
    r.charges = charges;
    r.rhythm = rule->rhythm;
    r.confidence = confidence;
    const Charge &latest = charges.last();
    r.name = latest.name;
    r.category = latest.category;
    r.amount = latest.amount;
    r.income = latest.amount > 0;
    r.last = latest.date;
    r.next = nextDate(r.last, usualDay(charges), r.rhythm);
    const qint64 since = r.last.daysTo(today);
    const int period = periodDays(r.rhythm);
    r.status = since <= 1.5 * period ? Status::Active : since <= 2.2 * period ? Status::Late : Status::Stopped;

    // A price increase: two equal charges, then a higher one, which started
    // the run of charges at the new price no more than two charges ago.
    const int n = int(charges.size());
    int runStart = n - 1;
    while (runStart > 0 && cents(charges.at(runStart - 1).amount) == cents(latest.amount)) {
        --runStart;
    }
    if (!r.income && r.status != Status::Stopped && runStart >= 2 && runStart >= n - 2) {
        const Charge &before = charges.at(runStart - 1);
        if (cents(charges.at(runStart - 2).amount) == cents(before.amount) && cents(latest.amount) > cents(before.amount)) {
            r.previousAmount = before.amount;
        }
    }
    return r;
}
}

QString normalizedDescription(const QString &description)
{
    const QString folded = Categories::sortKey(description);
    QString letters;
    letters.reserve(folded.size());
    for (const QChar c : folded) {
        letters.append(c.isLetter() ? c : u' ');
    }
    return letters.simplified();
}

QString groupKey(const QString &document, const QString &description, bool income)
{
    const QString direction = income ? u"in"_s : u"out"_s;
    QString digits;
    for (const QChar c : document) {
        if (c.isDigit()) {
            digits.append(c);
        }
    }
    if (!digits.isEmpty()) {
        return direction + u"|doc:"_s + digits;
    }
    const QString text = normalizedDescription(description);
    return text.isEmpty() ? QString() : direction + u"|desc:"_s + text;
}

int periodDays(Rhythm rhythm)
{
    switch (rhythm) {
    case Rhythm::Weekly:
        return 7;
    case Rhythm::Biweekly:
        return 14;
    case Rhythm::Monthly:
        return 30;
    case Rhythm::Quarterly:
        return 91;
    case Rhythm::Semiannual:
        return 182;
    case Rhythm::Annual:
        return 365;
    }
    return 30;
}

double monthlyAmount(double amount, Rhythm rhythm)
{
    switch (rhythm) {
    case Rhythm::Weekly:
        return amount * 52 / 12;
    case Rhythm::Biweekly:
        return amount * 26 / 12;
    case Rhythm::Monthly:
    case Rhythm::Quarterly:
    case Rhythm::Semiannual:
    case Rhythm::Annual:
        break;
    }
    return amount / months(rhythm);
}

QDate nextDate(const QDate &last, int day, Rhythm rhythm)
{
    if (rhythm == Rhythm::Weekly || rhythm == Rhythm::Biweekly) {
        return last.addDays(periodDays(rhythm));
    }
    // `day` in the month starting on `first`, or that month's last day.
    auto onDay = [day](const QDate &first) {
        return QDate(first.year(), first.month(), std::min(day, first.daysInMonth()));
    };
    // The date the last charge was due: `day` in its month or a neighbouring
    // one, whichever is closest (paid on the 1st, a charge of the 31st was
    // late, and the next one is still on the 31st).
    const QDate month(last.year(), last.month(), 1);
    QDate due = onDay(month);
    for (int shift : {-1, 1}) {
        const QDate other = onDay(month.addMonths(shift));
        if (std::abs(other.daysTo(last)) < std::abs(due.daysTo(last))) {
            due = other;
        }
    }
    return onDay(QDate(due.year(), due.month(), 1).addMonths(months(rhythm)));
}

QList<Recurrence> detect(const QList<Group> &groups, const QDate &today)
{
    QList<Recurrence> found;
    for (const Group &group : groups) {
        const QList<Charge> charges = byDay(group.charges);
        // Two monthly ones that together look biweekly (a salary in two parts,
        // two subscriptions of one company on different days).
        if (charges.size() >= 6 && meanGap(charges) < 20) {
            const QList<QList<Charge>> parts = splitByDayOfMonth(charges);
            QList<Recurrence> split;
            for (int i = 0; i < parts.size(); ++i) {
                if (const auto r = classify(group.key + u"#%1"_s.arg(i + 1), parts.at(i), today)) {
                    split.append(*r);
                }
            }
            if (!split.isEmpty()) {
                found.append(split);
                continue;
            }
        }
        if (const auto r = classify(group.key, charges, today)) {
            found.append(*r);
        }
    }
    return found;
}

QList<Recurrence> fromDatabase(const QDate &today)
{
    QSqlQuery q(Database::connection());
    // Counted movements only (not between own accounts); no installments; no
    // money into a card (refunds, bill payments).
    q.prepare(u"SELECT t.id, t.date, t.normalized_amount, t.counterparty_document, t.description,"
              " COALESCE(NULLIF(t.merchant, ''), NULLIF(t.counterparty_name, ''), t.description), t.category"
              " FROM transactions t JOIN accounts a ON a.id = t.account_id"
              " WHERE t.date >= ? AND t.date <= ? AND "_s
              + Database::countedSql()
              + u" AND COALESCE(t.total_installments, 0) <= 1 AND t.normalized_amount <> 0"
                " AND NOT (a.type = 'CREDIT' AND t.normalized_amount > 0)"
                " ORDER BY t.date"_s);
    q.addBindValue(today.addDays(-LookbackDays).toString(Qt::ISODate));
    q.addBindValue(today.toString(Qt::ISODate));
    q.exec();
    QHash<QString, int> index;
    QList<Group> groups;
    while (q.next()) {
        const double amount = q.value(2).toDouble();
        const QString key = groupKey(q.value(3).toString(), q.value(4).toString(), amount > 0);
        if (key.isEmpty()) {
            continue;
        }
        auto it = index.constFind(key);
        if (it == index.constEnd()) {
            it = index.insert(key, int(groups.size()));
            groups.append({key, {}});
        }
        groups[it.value()].charges.append(
            {q.value(0).toString(), QDate::fromString(q.value(1).toString(), Qt::ISODate), amount, q.value(5).toString(), q.value(6).toString()});
    }
    return detect(groups, today);
}

void applyChoices(QList<Recurrence> &recurrences, const QHash<QString, Choice> &choices)
{
    for (Recurrence &r : recurrences) {
        const auto it = choices.constFind(r.key);
        if (it == choices.constEnd() || r.last > it->last) {
            continue;
        }
        if (!it->active && r.status != Status::Stopped) {
            r.status = Status::Stopped;
            r.previousAmount = 0;
            r.chosen = true;
        } else if (it->active && r.status == Status::Stopped) {
            r.status = Status::Late;
            r.chosen = true;
        }
    }
}

bool activeByDates(const Recurrence &recurrence)
{
    const bool active = recurrence.status != Status::Stopped;
    return recurrence.chosen ? !active : active;
}
}
