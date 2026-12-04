// SPDX-License-Identifier: MIT
#include "recurringmodel.h"

#include "categories.h"
#include "database.h"
#include "money.h"
#include "recurring.h"

#include <KLocalizedString>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;
using Recurring::Recurrence;
using Recurring::Rhythm;
using Recurring::Status;

namespace
{
QString rhythmLabel(Rhythm rhythm)
{
    switch (rhythm) {
    case Rhythm::Weekly:
        return i18nc("@item how often a charge repeats", "Weekly");
    case Rhythm::Biweekly:
        return i18nc("@item how often a charge repeats", "Every two weeks");
    case Rhythm::Monthly:
        return i18nc("@item how often a charge repeats", "Monthly");
    case Rhythm::Quarterly:
        return i18nc("@item how often a charge repeats", "Every three months");
    case Rhythm::Semiannual:
        return i18nc("@item how often a charge repeats", "Every six months");
    case Rhythm::Annual:
        return i18nc("@item how often a charge repeats", "Yearly");
    }
    return QString();
}

QString statusKey(Status status)
{
    switch (status) {
    case Status::Active:
        return u"active"_s;
    case Status::Late:
        return u"late"_s;
    case Status::Stopped:
        return u"stopped"_s;
    }
    return QString();
}

// Section order: active expenses, active income, inactive, marked not
// recurring.
enum Section {
    Expenses,
    Income,
    Inactive,
    Hidden,
};

QString sectionLabel(Section section)
{
    switch (section) {
    case Expenses:
        return i18nc("@title:group recurring charges", "Expenses");
    case Income:
        return i18nc("@title:group recurring payments received", "Income");
    case Inactive:
        return i18nc("@title:group recurring charges that stopped or were switched off", "Inactive");
    case Hidden:
        return i18nc("@title:group recurrences the user dismissed", "Not recurring");
    }
    return QString();
}
}

RecurringModel::RecurringModel(QObject *parent)
    : RowListModel({"key",
                    "name",
                    "iconName",
                    "income",
                    "rhythmLabel",
                    "amount",
                    "monthlyAmount",
                    "lastLabel",
                    "nextLabel",
                    "lastShort",
                    "nextShort",
                    "status",
                    "active",
                    "previousAmount",
                    "change",
                    "hidden",
                    "section",
                    "charges"},
                   parent)
{
}

bool RecurringModel::showHidden() const
{
    return m_showHidden;
}

void RecurringModel::setShowHidden(bool show)
{
    if (m_showHidden != show) {
        m_showHidden = show;
        Q_EMIT showHiddenChanged();
        scheduleReload();
    }
}

double RecurringModel::monthlyExpenses() const
{
    return m_monthlyExpenses;
}

double RecurringModel::yearlyExpenses() const
{
    return m_monthlyExpenses * 12;
}

double RecurringModel::monthlyIncome() const
{
    return m_monthlyIncome;
}

int RecurringModel::expenseCount() const
{
    return m_expenseCount;
}

int RecurringModel::hiddenCount() const
{
    return m_hiddenCount;
}

QVariantList RecurringModel::increases() const
{
    return m_increases;
}

void RecurringModel::setRecurring(const QString &key, bool recurring)
{
    if (Database::setNotRecurring(key, !recurring)) {
        Database::instance()->notifyChanged();
    }
}

void RecurringModel::setActive(const QString &key, bool active)
{
    const auto it = m_byDates.constFind(key);
    if (it == m_byDates.constEnd()) {
        return;
    }
    const bool saved = active == it->first ? Database::clearRecurringChoice(key) : Database::setRecurringChoice(key, {active, it->second});
    if (saved) {
        Database::instance()->notifyChanged();
    }
}

QList<QVariantMap> RecurringModel::fetchRows()
{
    const QDate today = QDate::currentDate();
    const QStringList hiddenKeys = Database::notRecurringKeys();
    QList<Recurrence> recurrences = Recurring::fromDatabase(today);
    Recurring::applyChoices(recurrences, Database::recurringChoices());
    // Day and month only while that names one date (rows on a 360 dp phone).
    auto shortLabel = [&today](const QDate &date) {
        return std::abs(today.daysTo(date)) < 300 ? MoneyFormat::dayMonth(date) : MoneyFormat::shortDate(date);
    };

    struct Entry {
        Recurrence r;
        Section section;
        double monthly;
    };
    QList<Entry> entries;
    m_monthlyExpenses = 0;
    m_monthlyIncome = 0;
    m_expenseCount = 0;
    m_hiddenCount = 0;
    m_increases.clear();
    m_byDates.clear();
    for (const Recurrence &r : std::as_const(recurrences)) {
        m_byDates.insert(r.key, {Recurring::activeByDates(r), r.last});
        const double monthly = Recurring::monthlyAmount(std::abs(r.amount), r.rhythm);
        Section section = r.status == Status::Stopped ? Inactive : r.income ? Income : Expenses;
        if (hiddenKeys.contains(r.key)) {
            ++m_hiddenCount;
            if (!m_showHidden) {
                continue;
            }
            section = Hidden;
        } else if (section == Expenses) {
            m_monthlyExpenses += monthly;
            ++m_expenseCount;
            if (r.previousAmount != 0) {
                m_increases.append(QVariantMap{
                    {u"key"_s, r.key},
                    {u"name"_s, r.name},
                    {u"previousAmount"_s, std::abs(r.previousAmount)},
                    {u"amount"_s, std::abs(r.amount)},
                    {u"change"_s, (std::abs(r.amount) - std::abs(r.previousAmount)) / std::abs(r.previousAmount)},
                });
            }
        } else if (section == Income) {
            m_monthlyIncome += monthly;
        }
        entries.append({r, section, monthly});
    }

    std::stable_sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
        if (a.section != b.section) {
            return a.section < b.section;
        }
        if (a.section == Inactive || a.section == Hidden) {
            return a.r.last > b.r.last;
        }
        return a.monthly > b.monthly;
    });

    QList<QVariantMap> rows;
    for (const Entry &entry : std::as_const(entries)) {
        const Recurrence &r = entry.r;
        QVariantList charges;
        for (auto it = r.charges.crbegin(); it != r.charges.crend(); ++it) {
            charges.append(QVariantMap{{u"dateLabel"_s, MoneyFormat::shortDate(it->date)}, {u"amount"_s, it->amount}});
        }
        rows.append(QVariantMap{
            {u"key"_s, r.key},
            {u"name"_s, r.name},
            {u"iconName"_s, Categories::iconName(r.category)},
            {u"income"_s, r.income},
            {u"rhythmLabel"_s, rhythmLabel(r.rhythm)},
            {u"amount"_s, r.amount},
            {u"monthlyAmount"_s, entry.monthly},
            {u"lastLabel"_s, MoneyFormat::shortDate(r.last)},
            {u"nextLabel"_s, MoneyFormat::shortDate(r.next)},
            {u"lastShort"_s, shortLabel(r.last)},
            {u"nextShort"_s, shortLabel(r.next)},
            {u"status"_s, statusKey(r.status)},
            {u"active"_s, r.status != Status::Stopped},
            {u"previousAmount"_s, r.previousAmount},
            {u"change"_s, r.previousAmount != 0 ? QVariant((std::abs(r.amount) - std::abs(r.previousAmount)) / std::abs(r.previousAmount)) : QVariant()},
            {u"hidden"_s, entry.section == Hidden},
            {u"section"_s, sectionLabel(entry.section)},
            {u"charges"_s, charges},
        });
    }
    return rows;
}
