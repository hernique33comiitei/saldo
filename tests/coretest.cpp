// SPDX-License-Identifier: MIT
#include "banks.h"
#include "cardbills.h"
#include "cardtotals.h"
#include "categories.h"
#include "config.h"
#include "database.h"
#include "financesummary.h"
#include "money.h"
#include "paths.h"
#include "pluggyexport.h"
#include "pluggyparser.h"
#include "recurring.h"
#include "accountsmodel.h"
#include "balancehistorymodel.h"
#include "billchartmodel.h"
#include "billsmodel.h"
#include "cashflowmodel.h"
#include "categoryspendmodel.h"
#include "recurringmodel.h"
#include "transactionsmodel.h"

#include <KLocalizedString>
#include <KZip>

#include <QBuffer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTest>

#include <optional>

using namespace Qt::StringLiterals;

class CoreTest : public QObject
{
    Q_OBJECT

private:
    static QJsonObject fixture(const QString &name)
    {
        QFile file(QStringLiteral(FIXTURES_DIR) + u'/' + name);
        if (!file.open(QIODevice::ReadOnly)) {
            qFatal("missing fixture");
        }
        return QJsonDocument::fromJson(file.readAll()).object();
    }

    static QList<AccountRecord> accounts()
    {
        QList<AccountRecord> list;
        const QJsonArray results = fixture(u"accounts.json"_s).value("results"_L1).toArray();
        for (const QJsonValue &value : results) {
            list.append(PluggyParser::parseAccount(value.toObject()));
        }
        return list;
    }

    static QList<TransactionRecord> transactions()
    {
        QList<TransactionRecord> list;
        const QJsonArray results = fixture(u"transactions_v2.json"_s).value("results"_L1).toArray();
        for (const QJsonValue &value : results) {
            list.append(PluggyParser::parseTransaction(value.toObject(), u"CREDIT"_s));
        }
        return list;
    }

    static QByteArray compactJson(const QJsonObject &object)
    {
        return QJsonDocument(object).toJson(QJsonDocument::Compact);
    }

    // One group of charges: (date, amount) pairs.
    static Recurring::Group group(const QString &key, const QList<std::pair<QDate, double>> &charges)
    {
        Recurring::Group g{key, {}};
        int n = 0;
        for (const auto &[date, amount] : charges) {
            g.charges.append({u"%1-%2"_s.arg(key).arg(++n), date, amount, key, u"Video streaming"_s});
        }
        return g;
    }

    // `count` charges of `amount`, `days` apart (or calendar months apart when
    // `days` is 0), the last one on `last`.
    static QList<std::pair<QDate, double>> every(int days, int count, const QDate &last, double amount)
    {
        QList<std::pair<QDate, double>> list;
        for (int i = count - 1; i >= 0; --i) {
            list.append({days > 0 ? last.addDays(-days * i) : last.addMonths(-i), amount});
        }
        return list;
    }

    static std::optional<Recurring::Recurrence> detectOne(const Recurring::Group &g, const QDate &today)
    {
        const QList<Recurring::Recurrence> found = Recurring::detect({g}, today);
        if (found.size() != 1) {
            return std::nullopt;
        }
        return found.first();
    }

    QTemporaryDir m_dir;

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        Paths::setOverrideDir(m_dir.path());
    }

    void parseItem()
    {
        const ItemRecord item = PluggyParser::parseItem(fixture(u"item.json"_s));
        QCOMPARE(item.id, u"3fa85f64-5717-4562-b3fc-2c963f66afa6"_s);
        QCOMPARE(item.connectorName, u"MeuPluggy"_s);
        QCOMPARE(item.status, u"UPDATED"_s);
        QVERIFY(item.errorCode.isEmpty());
        QCOMPARE(item.lastUpdatedAt, QDateTime(QDate(2026, 11, 21), QTime(9, 15), QTimeZone::UTC));
        QVERIFY(item.consentExpiresAt.isValid());
    }

    void axisLabels()
    {
        // The unit and decimals follow the step, so one axis reads alike.
        // (Translated: "R$ 20K" in English, "R$ 20 mil" in Portuguese.)
        const QString thousands = MoneyFormat::axisLabel(20000, 5000);
        QVERIFY2(thousands.startsWith(u"R$"_s) && thousands.contains(u"20"_s) && !thousands.contains(u','), qPrintable(thousands));
        const QString five = MoneyFormat::axisLabel(5000, 5000);
        QVERIFY2(five.contains(u'5') && !five.contains(u"5.000"_s) && !five.contains(u','), qPrintable(five));
        // Millions only when the step is in millions: a 500K step stays in thousands.
        const QString millions = MoneyFormat::axisLabel(3000000, 1000000);
        QVERIFY2(millions.contains(u'3') && !millions.contains(u"000"_s), qPrintable(millions));
        const QString halfMillions = MoneyFormat::axisLabel(1500000, 500000);
        QVERIFY2(halfMillions.contains(u"1.500"_s), qPrintable(halfMillions));
        const QString zero = MoneyFormat::axisLabel(0, 5000);
        QVERIFY2(!zero.contains(u'K') && zero.contains(u'0'), qPrintable(zero));
        const QString small = MoneyFormat::axisLabel(23600, 100);
        QVERIFY2(small.contains(u"23.600"_s) && !small.contains(u'K'), qPrintable(small));
    }

    void datesFollowTheAppNotTheSystem()
    {
        // A phone set to English (US) with the app in Portuguese showed
        // 11/30/26 and "November de 2026".
        const QLocale previous;
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
        const QDate day(2026, 11, 30);

        KLocalizedString::setLanguages({u"pt_BR"_s});
        QCOMPARE(MoneyFormat::shortDate(day), u"30/11/2026"_s);
        QCOMPARE(MoneyFormat::dayMonth(day), u"30/11"_s);
        QVERIFY2(MoneyFormat::monthLabel(day).startsWith(u"Novembro"_s), qPrintable(MoneyFormat::monthLabel(day)));
        QCOMPARE(Categories::displayName(u"Groceries"_s, u"Supermercado"_s), u"Supermercado"_s);
        QCOMPARE(MoneyFormat::number(12.34, 1), u"12,3"_s);
        const QString dollars = MoneyFormat::format(1234.5, u"USD"_s);
        QVERIFY2(dollars.startsWith(u"US$"_s) && dollars.endsWith(u"1.234,50"_s), qPrintable(dollars));

        // In English the names change, the numbers stay Brazilian (like the money).
        KLocalizedString::setLanguages({u"en"_s});
        QCOMPARE(MoneyFormat::shortDate(day), u"30/11/2026"_s);
        QVERIFY2(MoneyFormat::monthLabel(day).startsWith(u"November"_s), qPrintable(MoneyFormat::monthLabel(day)));
        QCOMPARE(Categories::displayName(u"Groceries"_s, u"Supermercado"_s), u"Groceries"_s);
        QCOMPARE(MoneyFormat::number(12.34, 1), u"12,3"_s);

        KLocalizedString::clearLanguages();
        QLocale::setDefault(previous);
    }

    void dayMonthLabels()
    {
        // Chart axes: the short date without the year, whatever the locale.
        // ("22/11" in pt_BR, "11/22" in en_US, "22 Nov" in the C locale.)
        const QString label = MoneyFormat::dayMonth(QDate(2026, 11, 22));
        QVERIFY2(label.contains(u"22"_s) && !label.contains(u"26"_s), qPrintable(label));
        QVERIFY(MoneyFormat::dayMonth(QDate()).isEmpty());
    }

    void languagePreference()
    {
        Config *config = Config::instance();
        config->setLanguage(u"pt_BR"_s);
        QCOMPARE(config->language(), u"pt_BR"_s);
        QCOMPARE(Config::storedLanguage(), u"pt_BR"_s); // what main.cpp reads at startup
        config->setLanguage(u"xx"_s); // not offered: ignored
        QCOMPARE(config->language(), u"pt_BR"_s);
        config->setLanguage(QString());
        QVERIFY(Config::storedLanguage().isEmpty());
    }

    void parseAccounts()
    {
        const QList<AccountRecord> list = accounts();
        QCOMPARE(list.size(), 3);

        const AccountRecord &checking = list.at(0);
        QCOMPARE(checking.type, u"BANK"_s);
        QCOMPARE(checking.marketingName, u"Conta Digital"_s);
        QCOMPARE(checking.balance, 1520.75);
        QCOMPARE(checking.taxNumber, u"00000000000"_s);
        QVERIFY(!checking.hasCredit);

        const AccountRecord &card = list.at(1);
        QVERIFY(card.hasCredit);
        QCOMPARE(card.creditLimit, 10000.0);
        QCOMPARE(card.availableCreditLimit, 7900.0);
        QCOMPARE(card.minimumPayment, 315.06);
        QCOMPARE(card.brand, u"MASTERCARD"_s);
        // Calendar day must not shift with the local time zone.
        QCOMPARE(card.dueDate, QDate(2026, 12, 10));
        QCOMPARE(card.closeDate, QDate(2026, 12, 3));
    }

    void parseTransactions()
    {
        const QList<TransactionRecord> list = transactions();
        QCOMPARE(list.size(), 3);

        // Card purchase: positive at Pluggy, money going out for the user.
        QCOMPARE(list.at(0).amount, 159.2);
        QCOMPARE(list.at(0).normalizedAmount, -159.2);
        QCOMPARE(list.at(0).date, QDate(2026, 11, 15));
        QCOMPARE(list.at(0).installmentNumber, 2);
        QCOMPARE(list.at(0).totalInstallments, 6);
        QCOMPARE(list.at(0).merchant, u"Exemplo Supermercados"_s);
        QCOMPARE(list.at(0).billId, u"bill-1"_s);

        // Card payment: negative at Pluggy, positive for the card.
        QCOMPARE(list.at(1).normalizedAmount, 1800.0);

        // Foreign currency: the converted amount is used.
        QCOMPARE(list.at(2).amount, 112.5);
        QCOMPARE(list.at(2).currency, u"BRL"_s);
        QCOMPARE(list.at(2).status, u"PENDING"_s);

        // Bank accounts keep Pluggy's sign.
        QCOMPARE(PluggyParser::normalizedAmount(u"BANK"_s, -50.0), -50.0);

        // The object as Pluggy sent it, for the data export.
        QCOMPARE(QJsonDocument::fromJson(list.at(0).raw).object().value("id"_L1).toString(), list.at(0).id);
    }

    void installmentDates()
    {
        auto installment = [](const QString &date, int number, const QString &purchaseDate) {
            const QJsonObject card{{u"installmentNumber"_s, number}, {u"totalInstallments"_s, 10}, {u"purchaseDate"_s, purchaseDate}};
            return PluggyParser::parseTransaction(QJsonObject{{u"id"_s, u"i"_s}, {u"date"_s, date}, {u"amount"_s, 178.46}, {u"creditCardMetadata"_s, card}},
                                                  u"CREDIT"_s);
        };
        // Still to come, dated on the purchase day: moved to its own month,
        // Pluggy's date kept for the sync window.
        TransactionRecord t = installment(u"2026-04-12T00:00:00.000Z"_s, 9, u"2026-04-12T12:56:17.000Z"_s);
        QCOMPARE(t.date, QDate(2026, 12, 12));
        QCOMPARE(t.sourceDate, QDate(2026, 4, 12));
        QCOMPARE(t.purchaseDate, u"2026-04-12T12:56:17.000Z"_s);
        // Dated by the bank already, or the first installment: unchanged.
        t = installment(u"2026-08-10T00:00:00.000Z"_s, 5, u"2026-04-12T12:56:17.000Z"_s);
        QCOMPARE(t.date, QDate(2026, 8, 10));
        QCOMPARE(t.sourceDate, QDate(2026, 8, 10));
        t = installment(u"2026-04-12T00:00:00.000Z"_s, 1, u"2026-04-12T12:56:17.000Z"_s);
        QCOMPARE(t.date, QDate(2026, 4, 12));
    }

    void cardTotalsSkipSharedLimits()
    {
        const QList<CardLimitRow> cards = {
            {u"main"_s, u"item"_s, u"MAIN"_s, 10000, 7900},
            {u"virtual"_s, u"item"_s, u"MAIN"_s, 10000, 7900}, // same limit, same connection
            {u"extra"_s, u"item"_s, u"ADDITIONAL"_s, 10000, 7900},
            {u"other"_s, u"item2"_s, u"MAIN"_s, 5000, 5000},
        };
        CardTotals totals = computeCardTotals(cards, {});
        QCOMPARE(totals.limit, 15000.0);
        QCOMPARE(totals.used, 2100.0);
        QCOMPARE(totals.available, 12900.0);
        QVERIFY(totals.shared.contains(u"virtual"_s));
        QVERIFY(totals.shared.contains(u"extra"_s));

        totals = computeCardTotals(cards, {u"other"_s});
        QCOMPARE(totals.limit, 10000.0);
        QCOMPARE(totals.usedRatio(), 0.21);
    }

    void categories()
    {
        QCOMPARE(Categories::iconName(u"Groceries"_s), u"food"_s);
        QCOMPARE(Categories::iconName(u"Healthcare"_s), u"love"_s);
        QCOMPARE(Categories::iconName(u"Credit card payment"_s), u"view-financial-account-credit-card-symbolic"_s);
        QCOMPARE(Categories::iconName(QString()), u"tag-symbolic"_s);
        QCOMPARE(Categories::displayName(QString(), QString()).isEmpty(), false);

        // Sorted without accents or case, the same on every platform.
        QVERIFY(Categories::sortKey(u"Água"_s) < Categories::sortKey(u"Banco"_s));
        QVERIFY(Categories::sortKey(u"educação"_s) < Categories::sortKey(u"Energia"_s));
        QCOMPARE(Categories::sortKey(u"Saúde"_s), Categories::sortKey(u"SAUDE"_s));
    }

    void itemIdValidation()
    {
        QVERIFY(Config::isValidItemId(u"3fa85f64-5717-4562-b3fc-2c963f66afa6"_s));
        QVERIFY(Config::isValidItemId(u" 3FA85F64-5717-4562-B3FC-2C963F66AFA6 "_s));
        QVERIFY(!Config::isValidItemId(u"not-an-id"_s));
        QVERIFY(!Config::isValidItemId(u"id: 3fa85f64-5717-4562-b3fc-2c963f66afa6"_s));

        // Pasting a whole line, or several items at once, keeps only the IDs.
        const QStringList ids = Config::findIds(u"Itens Conectados\n3FA85F64-5717-4562-B3FC-2C963F66AFA6  MeuPluggy\n"
                                                "0f9c2f5e-3c1a-4d1e-9a51-6f7d1b8e4a01 3fa85f64-5717-4562-b3fc-2c963f66afa6"_s);
        QCOMPARE(ids, (QStringList{u"3fa85f64-5717-4562-b3fc-2c963f66afa6"_s, u"0f9c2f5e-3c1a-4d1e-9a51-6f7d1b8e4a01"_s}));
        QVERIFY(Config::findIds(u"pluggy_sk_abc"_s).isEmpty());
    }

    void connectionNames()
    {
        Config *config = Config::instance();
        const QString id = u"3fa85f64-5717-4562-b3fc-2c963f66afa6"_s;
        // Meu Pluggy items are all called "MeuPluggy": fall back to the id.
        QVERIFY(config->displayItemName(id, u"MeuPluggy"_s).endsWith(u"3fa8"_s));
        QCOMPARE(config->displayItemName(id, u"Banco Exemplo"_s), u"Banco Exemplo"_s);
        // ...or to the bank its accounts' transfer numbers name.
        QCOMPARE(bankName(u"077"_s), u"Inter"_s);
        QVERIFY(bankName(u"999"_s).isEmpty());
        QCOMPARE(config->displayItemName(id, u"MeuPluggy"_s, u"Inter"_s), u"Inter · 3fa8"_s);
        QVERIFY(Database::clearAll());
        AccountRecord card;
        card.id = u"card"_s;
        card.itemId = id;
        card.type = u"CREDIT"_s;
        AccountRecord checking = card;
        checking.id = u"checking"_s;
        checking.type = u"BANK"_s;
        checking.raw = R"({"bankData":{"transferNumber":"260/0001/12345-6"}})";
        QVERIFY(Database::replaceAccounts(id, {card, checking}));
        QCOMPARE(Database::itemInstitution(id), u"Nubank"_s);
        config->setItemName(id, u"  Nubank "_s);
        QCOMPARE(config->itemName(id), u"Nubank"_s);
        QCOMPARE(config->displayItemName(id, u"MeuPluggy"_s), u"Nubank"_s);
        config->setItemName(id, QString());
        QVERIFY(config->itemName(id).isEmpty());
    }

    void databaseReconcileWindow()
    {
        const QString item = u"3fa85f64-5717-4562-b3fc-2c963f66afa6"_s;
        QVERIFY(Database::upsertItem(PluggyParser::parseItem(fixture(u"item.json"_s))));
        QVERIFY(Database::replaceAccounts(item, accounts()));
        QVERIFY(Database::replaceTransactions(u"acc-card-main"_s, QDate(), transactions()));

        auto count = [](const QString &where) {
            QSqlQuery q(Database::connection());
            q.exec(u"SELECT COUNT(*) FROM transactions WHERE "_s + where);
            return q.next() ? q.value(0).toInt() : -1;
        };
        QCOMPARE(count(u"1 = 1"_s), 3);

        // Re-sync from Nov 12: tx-3 (pending) vanished upstream, tx-1 is kept,
        // tx-2 (Nov 10) is outside the window and must survive.
        QList<TransactionRecord> window = transactions();
        window.removeAt(2);
        window.removeAt(1);
        QVERIFY(Database::replaceTransactions(u"acc-card-main"_s, QDate(2026, 11, 12), window));
        QCOMPARE(count(u"1 = 1"_s), 2);
        QCOMPARE(count(u"id = 'tx-3'"_s), 0);
        QCOMPARE(count(u"id = 'tx-2'"_s), 1);

        // An account that disappears takes its transactions with it.
        QList<AccountRecord> remaining = accounts();
        remaining.removeAt(1);
        QVERIFY(Database::replaceAccounts(item, remaining));
        QCOMPARE(count(u"account_id = 'acc-card-main'"_s), 0);
    }

    void summaryTotals()
    {
        const QString item = u"3fa85f64-5717-4562-b3fc-2c963f66afa6"_s;
        Config::instance()->setItemIds({item});
        QVERIFY(Database::replaceAccounts(item, accounts()));

        const QDate today = QDate::currentDate();
        QList<TransactionRecord> list = transactions();
        for (TransactionRecord &t : list) {
            t.date = today;
        }
        QVERIFY(Database::replaceTransactions(u"acc-card-main"_s, QDate(), list));

        QVERIFY(Database::detectInternalTransfers()); // the card payment is internal
        FinanceSummary *summary = FinanceSummary::instance();
        summary->reload();
        QCOMPARE(summary->totalCash(), 1520.75);
        QCOMPARE(summary->cardLimit(), 10000.0); // the virtual card shares the limit
        QCOMPARE(summary->cardUsed(), 2100.0);
        // The card payment is an internal movement: not income.
        QCOMPARE(summary->monthIncome(), 0.0);
        QCOMPARE(summary->monthExpenses(), 159.2 + 112.5);
        QCOMPARE(summary->connectionCount(), 1);
        QVERIFY(summary->hasData());
    }

    // Notices (an authorization expiring soon) only inform; a connection that
    // stopped until the user acts sets actionNeeded, which makes the widget
    // ask for attention in the tray.
    void attentionAndActionNeeded()
    {
        const QString itemId = u"3fa85f64-5717-4562-b3fc-2c963f66afa6"_s;
        Config::instance()->setItemIds({itemId});
        const ItemRecord fixtureItem = PluggyParser::parseItem(fixture(u"item.json"_s));
        const QDateTime now = QDateTime::currentDateTimeUtc();
        FinanceSummary *summary = FinanceSummary::instance();

        ItemRecord item = fixtureItem;
        item.status = u"UPDATED"_s;
        item.errorCode.clear();
        item.lastUpdatedAt = now;
        item.consentExpiresAt = now.addDays(10);
        QVERIFY(Database::upsertItem(item));
        summary->reload();
        QCOMPARE(summary->attention().size(), 1);
        QVERIFY(!summary->actionNeeded());

        item.consentExpiresAt = now.addDays(-1);
        QVERIFY(Database::upsertItem(item));
        summary->reload();
        QVERIFY(summary->actionNeeded());

        item.consentExpiresAt = now.addDays(200);
        item.status = u"LOGIN_ERROR"_s;
        QVERIFY(Database::upsertItem(item));
        summary->reload();
        QCOMPARE(summary->attention().size(), 1);
        QVERIFY(summary->actionNeeded());

        QVERIFY(Database::upsertItem(fixtureItem));
        summary->reload();
    }

    void internalTransfers()
    {
        QVERIFY(Database::clearAll());
        const QDate today = QDate::currentDate();
        const QDate d1 = QDate(today.year(), today.month(), 1);

        auto account = [](const QString &id, const QString &type, const QString &taxNumber) {
            AccountRecord a;
            a.id = id;
            a.itemId = u"item-x"_s;
            a.type = type;
            a.taxNumber = taxNumber;
            a.currency = u"BRL"_s;
            return a;
        };
        QVERIFY(Database::replaceAccounts(u"item-x"_s,
                                          {account(u"inter"_s, u"BANK"_s, u"11111111111"_s),
                                           account(u"btg"_s, u"BANK"_s, u"22222222000199"_s),
                                           account(u"card"_s, u"CREDIT"_s, QString())}));

        auto tx = [](const QString &id, const QString &accountType, const QDate &date, const QString &category, double normalized,
                     const QString &document = QString()) {
            TransactionRecord t;
            t.id = id;
            t.date = date;
            t.category = category;
            t.normalizedAmount = normalized;
            t.amount = accountType == "CREDIT"_L1 ? -normalized : normalized;
            t.counterpartyDocument = document;
            return t;
        };
        // inter: 5k PIX to BTG (own, other document), PIX to a friend, PIX to
        // own CPF elsewhere, card bill paid with a generic "Transfers", salary
        // and a taxi ride that happens to match a reimbursement on BTG.
        QVERIFY(Database::replaceTransactions(u"inter"_s,
                                              QDate(),
                                              {tx(u"pix-to-btg"_s, u"BANK"_s, d1, u"Transfer - PIX"_s, -5000),
                                               tx(u"pix-friend"_s, u"BANK"_s, d1, u"Transfer - PIX"_s, -50, u"99999999999"_s),
                                               tx(u"pix-own-cpf"_s, u"BANK"_s, d1, u"Transfer - PIX"_s, -200, u"11111111111"_s),
                                               tx(u"bill"_s, u"BANK"_s, d1.addDays(4), u"Transfers"_s, -300),
                                               tx(u"salary"_s, u"BANK"_s, d1, u"Salary"_s, 1000),
                                               tx(u"taxi"_s, u"BANK"_s, d1, u"Taxi and ride-hailing"_s, -80)}));
        // btg: receives the 5k, pays a 5k bill, gets the taxi money back.
        QVERIFY(Database::replaceTransactions(u"btg"_s,
                                              QDate(),
                                              {tx(u"pix-from-inter"_s, u"BANK"_s, d1.addDays(1), u"Transfer - PIX"_s, 5000),
                                               tx(u"boleto"_s, u"BANK"_s, d1.addDays(2), u"Bills"_s, -5000),
                                               tx(u"taxi-back"_s, u"BANK"_s, d1, u"Taxi and ride-hailing"_s, 80)}));
        // card: a purchase, the bill payment (Pluggy says "Shopping") and a refund.
        QVERIFY(Database::replaceTransactions(u"card"_s,
                                              QDate(),
                                              {tx(u"groceries"_s, u"CREDIT"_s, d1, u"Groceries"_s, -100),
                                               tx(u"payment"_s, u"CREDIT"_s, d1.addDays(5), u"Shopping"_s, 300),
                                               tx(u"refund"_s, u"CREDIT"_s, d1.addDays(2), u"Shopping"_s, 20)}));

        QVERIFY(Database::detectInternalTransfers());
        auto internal = [](const QString &id) {
            QSqlQuery q(Database::connection());
            q.prepare(u"SELECT internal, internal_reason FROM transactions WHERE id = ?"_s);
            q.addBindValue(id);
            q.exec();
            return q.next() ? std::make_pair(q.value(0).toInt(), q.value(1).toString()) : std::make_pair(-1, QString());
        };
        QCOMPARE(internal(u"pix-to-btg"_s), std::make_pair(1, u"pair"_s));
        QCOMPARE(internal(u"pix-from-inter"_s), std::make_pair(1, u"pair"_s));
        QCOMPARE(internal(u"pix-own-cpf"_s), std::make_pair(1, u"document"_s));
        QCOMPARE(internal(u"bill"_s), std::make_pair(1, u"card-payment"_s));
        QCOMPARE(internal(u"payment"_s), std::make_pair(1, u"card-payment"_s));
        QCOMPARE(internal(u"pix-friend"_s).first, 0);
        QCOMPARE(internal(u"boleto"_s).first, 0);
        QCOMPARE(internal(u"refund"_s).first, 0);
        // Same amount, but not transfers: a coincidence, not a pair.
        QCOMPARE(internal(u"taxi"_s).first, 0);
        QCOMPARE(internal(u"taxi-back"_s).first, 0);

        // The user's example: 5k moved Inter → BTG, then a 5k bill paid on BTG
        // is 5k of expenses, not 10k.
        FinanceSummary *summary = FinanceSummary::instance();
        summary->reload();
        // income: salary 1000 + taxi money back 80 (card money is never income)
        QCOMPARE(summary->monthIncome(), 1080.0);
        // expenses: friend 50 + boleto 5000 + taxi 80 + groceries 100 - refund 20
        QCOMPARE(summary->monthExpenses(), 5210.0);

        // Manual overrides win, and can be undone.
        QVERIFY(Database::setInternalOverride(u"pix-friend"_s, 1));
        QCOMPARE(internal(u"pix-friend"_s), std::make_pair(1, u"manual"_s));
        QVERIFY(Database::setInternalOverride(u"pix-to-btg"_s, 0));
        QCOMPARE(internal(u"pix-to-btg"_s), std::make_pair(0, u"manual-counted"_s));
        QVERIFY(Database::setInternalOverride(u"pix-friend"_s, -1));
        QVERIFY(Database::setInternalOverride(u"pix-to-btg"_s, -1));
        QCOMPARE(internal(u"pix-friend"_s).first, 0);
        QCOMPARE(internal(u"pix-to-btg"_s), std::make_pair(1, u"pair"_s));

        // Overrides survive a cache wipe (they are the user's decisions).
        QVERIFY(Database::setInternalOverride(u"boleto"_s, 1));
        QVERIFY(Database::clearAll());
        QSqlQuery q(Database::connection());
        q.exec(u"SELECT COUNT(*) FROM transaction_overrides WHERE id = 'boleto'"_s);
        QVERIFY(q.next());
        QCOMPARE(q.value(0).toInt(), 1);
        QVERIFY(Database::setInternalOverride(u"boleto"_s, -1));
    }

    void keepsWhatPluggyLeftOut()
    {
        QVERIFY(Database::clearAll());
        AccountRecord card;
        card.id = u"card"_s;
        card.itemId = u"item-k"_s;
        card.type = u"CREDIT"_s;
        card.hasCredit = true;
        card.creditLimit = 3000;
        card.availableCreditLimit = 1200;
        card.dueDate = QDate(2026, 11, 10);
        QVERIFY(Database::replaceAccounts(card.itemId, {card}));

        // The next sync brings the card without creditData: limit and dates stay.
        AccountRecord bare;
        bare.id = card.id;
        bare.itemId = card.itemId;
        bare.type = u"CREDIT"_s;
        bare.balance = 1900;
        QVERIFY(Database::replaceAccounts(card.itemId, {bare}));
        QSqlQuery q(Database::connection());
        q.exec(u"SELECT credit_limit, available_credit_limit, due_date, balance FROM accounts WHERE id = 'card'"_s);
        QVERIFY(q.next());
        QCOMPARE(q.value(0).toDouble(), 3000.0);
        QCOMPARE(q.value(1).toDouble(), 1200.0);
        QCOMPARE(q.value(2).toString(), u"2026-11-10"_s);
        QCOMPARE(q.value(3).toDouble(), 1900.0); // the rest is new

        // A position marked as withdrawn that still has money is still held.
        InvestmentRecord gone;
        gone.id = u"gone"_s;
        gone.itemId = card.itemId;
        gone.status = u"TOTAL_WITHDRAWAL"_s;
        InvestmentRecord stale = gone;
        stale.id = u"stale"_s;
        stale.balance = 250;
        InvestmentRecord active = gone;
        active.id = u"active"_s;
        active.status = u"ACTIVE"_s;
        active.balance = 100;
        QVERIFY(Database::replaceInvestments(card.itemId, {gone, stale, active}));
        FinanceSummary::instance()->reload();
        QCOMPARE(FinanceSummary::instance()->totalInvested(), 350.0);
    }

    void transferPairsClosestFirst()
    {
        QVERIFY(Database::clearAll());
        AccountRecord bank;
        bank.id = u"bank"_s;
        bank.itemId = u"item-p"_s;
        bank.type = u"BANK"_s;
        AccountRecord card = bank;
        card.id = u"card"_s;
        card.type = u"CREDIT"_s;
        QVERIFY(Database::replaceAccounts(bank.itemId, {bank, card}));
        auto tx = [](const QString &id, const QDate &date, const QString &category, double normalized) {
            TransactionRecord t;
            t.id = id;
            t.date = date;
            t.category = category;
            t.normalizedAmount = normalized;
            return t;
        };
        // Two equal transfers out, six days apart; the card got the money on
        // the day of the second one. Walking the outflows by date paired it
        // with the first.
        QVERIFY(Database::replaceTransactions(bank.id,
                                              QDate(),
                                              {tx(u"early"_s, QDate(2026, 3, 10), u"Transfers"_s, -1000),
                                               tx(u"same-day"_s, QDate(2026, 3, 16), u"Transfers"_s, -1000)}));
        QVERIFY(Database::replaceTransactions(card.id, QDate(), {tx(u"payment"_s, QDate(2026, 3, 16), u"Shopping"_s, 1000)}));
        QVERIFY(Database::detectInternalTransfers());
        auto match = [](const QString &id) {
            QSqlQuery q(Database::connection());
            q.prepare(u"SELECT internal, COALESCE(internal_match, '') FROM transactions WHERE id = ?"_s);
            q.addBindValue(id);
            q.exec();
            return q.next() ? std::make_pair(q.value(0).toInt(), q.value(1).toString()) : std::make_pair(-1, QString());
        };
        QCOMPARE(match(u"same-day"_s), std::make_pair(1, u"payment"_s));
        QCOMPARE(match(u"early"_s), std::make_pair(0, QString()));
    }

    void balanceSnapshots()
    {
        QVERIFY(Database::clearAll());
        AccountRecord bank;
        bank.id = u"snap-bank"_s;
        bank.itemId = u"item-s"_s;
        bank.type = u"BANK"_s;
        bank.balance = 100;
        QVERIFY(Database::replaceAccounts(u"item-s"_s, {bank}));
        const QDate today = QDate::currentDate();
        QVERIFY(Database::recordBalanceSnapshot(today.addDays(-1)));
        bank.balance = 250;
        QVERIFY(Database::replaceAccounts(u"item-s"_s, {bank}));
        QVERIFY(Database::recordBalanceSnapshot(today));

        BalanceHistoryModel model;
        model.reload();
        QCOMPARE(model.count(), 2);
        QCOMPARE(model.get(0).value(u"total"_s).toDouble(), 100.0);
        QCOMPARE(model.get(1).value(u"total"_s).toDouble(), 250.0);
        QCOMPARE(model.minValue(), 100.0);
        QCOMPARE(model.maxValue(), 250.0);
    }

    void cardBills()
    {
        QVERIFY(Database::clearAll());
        const QDate today = QDate::currentDate();
        const QDate lastClosing = today.addDays(-20);
        const QDate lastDue = today.addDays(-13);

        AccountRecord card;
        card.id = u"gold"_s;
        card.itemId = u"item-c"_s;
        card.type = u"CREDIT"_s;
        card.creditLimit = 5000;
        card.availableCreditLimit = 1800.0;
        card.balance = 3200.0; // whole debt, future installments included
        card.closeDate = lastClosing;
        card.dueDate = lastDue;
        QVERIFY(Database::replaceAccounts(u"item-c"_s, {card}));

        BillRecord closed;
        closed.id = u"bill-nov"_s;
        closed.accountId = card.id;
        closed.closingDate = lastClosing;
        closed.dueDate = lastDue;
        closed.totalAmount = 1500.5;
        QVERIFY(Database::replaceBills(card.id, {closed}));

        auto tx = [](const QString &id, const QDate &date, double normalized, const QString &billId, const QString &category = QString()) {
            TransactionRecord t;
            t.id = id;
            t.date = date;
            t.normalizedAmount = normalized;
            t.billId = billId;
            t.category = category;
            return t;
        };
        QVERIFY(Database::replaceTransactions(card.id,
                                              QDate(),
                                              {tx(u"old-purchase"_s, lastClosing.addDays(-5), -1500.5, u"bill-nov"_s),
                                               tx(u"new-purchase"_s, today.addDays(-3), -900.1, QString()),
                                               // installment 7/10 of an April purchase: old date, open bill
                                               tx(u"installment"_s, today.addMonths(-7), -410.25, QString()),
                                               tx(u"refund"_s, today.addDays(-2), 20, QString(), u"Shopping"_s),
                                               tx(u"payment"_s, lastDue, 1500.5, QString(), u"Credit card payment"_s)}));
        QVERIFY(Database::detectInternalTransfers());

        CardBill bill = computeCardBill(card.id, card.closeDate, card.dueDate);
        QVERIFY(bill.known);
        QCOMPARE(bill.open, 900.1 + 410.25 - 20);
        QCOMPARE(bill.closedToPay, 0.0); // due date passed
        QVERIFY(bill.lastPaid());
        QVERIFY(!bill.lastOverdue());
        QCOMPARE(bill.lastTotal, 1500.5);
        QCOMPARE(bill.openClosing, lastClosing.addMonths(1));
        QCOMPARE(bill.openDue, lastDue.addMonths(1));
        QCOMPARE(bill.toPay(), bill.open);

        // A sync re-reads the whole open bill (from a week before the last
        // closing), whatever creditData says, and never more than two months.
        QCOMPARE(cardRereadFrom(card.id, QDate(), QDate(), today), lastClosing.addDays(-7));
        QCOMPARE(cardRereadFrom(card.id, today.addDays(-90), QDate(), today), lastClosing.addDays(-7));
        QCOMPARE(cardRereadFrom(u"no-such-card"_s, today.addDays(-12), today.addDays(-5), today), today.addDays(-19));
        QCOMPARE(cardRereadFrom(u"no-such-card"_s, QDate(), today.addDays(-5), today), today.addDays(-19));
        QCOMPARE(cardRereadFrom(u"no-such-card"_s, today.addDays(-200), QDate(), today), today.addMonths(-2));
        QVERIFY(!cardRereadFrom(u"no-such-card"_s, QDate(), QDate(), today).isValid());

        FinanceSummary *summary = FinanceSummary::instance();
        summary->reload();
        QCOMPARE(summary->nextBills(), 900.1 + 410.25 - 20);
        QCOMPARE(summary->nextBillDue(), lastDue.addMonths(1));

        // A closed bill that is not due yet, half paid: what is left is to pay too.
        closed.closingDate = today.addDays(-4);
        closed.dueDate = today.addDays(3);
        closed.totalAmount = 1000;
        QVERIFY(Database::replaceBills(card.id, {closed}));
        QVERIFY(Database::replaceTransactions(card.id,
                                              QDate(),
                                              {tx(u"billed"_s, today.addDays(-10), -1000, u"bill-nov"_s),
                                               tx(u"open"_s, today.addDays(-1), -50, QString()),
                                               tx(u"half-payment"_s, today.addDays(-1), 400, QString(), u"Credit card payment"_s)}));
        QVERIFY(Database::detectInternalTransfers());
        bill = computeCardBill(card.id, QDate(), QDate());
        QCOMPARE(bill.closedToPay, 600.0);
        QCOMPARE(bill.open, 50.0);
        QCOMPARE(bill.nextDue(), today.addDays(3));
        QCOMPARE(bill.toPay(), 650.0);
        QVERIFY(!bill.lastPaid());
        QVERIFY(!bill.lastOverdue());

        // Due date passed and no payment showed up: flagged, but not added to
        // what is to pay next (Pluggy may simply not list the payment).
        closed.closingDate = today.addDays(-12);
        closed.dueDate = today.addDays(-5);
        QVERIFY(Database::replaceBills(card.id, {closed}));
        QVERIFY(Database::replaceTransactions(card.id, QDate(), {tx(u"billed"_s, today.addDays(-20), -1000, u"bill-nov"_s), tx(u"open"_s, today.addDays(-1), -50, QString())}));
        QVERIFY(Database::detectInternalTransfers());
        bill = computeCardBill(card.id, QDate(), QDate());
        QVERIFY(bill.lastOverdue());
        QCOMPARE(bill.lastUnpaid, 1000.0);
        QCOMPARE(bill.closedToPay, 0.0);
        QCOMPARE(bill.toPay(), 50.0);

        // A bill without its closing date closed a week before it was due.
        closed.closingDate = QDate();
        QVERIFY(Database::replaceBills(card.id, {closed}));
        QCOMPARE(cardRereadFrom(card.id, QDate(), QDate(), today), today.addDays(-5 - 7 - 7));

        // No bills and no billIds at all: fall back to the creditData closing date.
        QVERIFY(Database::replaceBills(card.id, {}));
        QVERIFY(Database::replaceTransactions(card.id, QDate(), {tx(u"a"_s, today.addDays(-30), -70, QString()), tx(u"b"_s, today.addDays(-2), -30, QString())}));
        bill = computeCardBill(card.id, today.addDays(-10), today.addDays(-3));
        QVERIFY(bill.known);
        QCOMPARE(bill.open, 30.0);
    }

    void futureInstallments()
    {
        QVERIFY(Database::clearAll());
        const QDate today = QDate::currentDate();
        AccountRecord card;
        card.id = u"mp"_s;
        card.itemId = u"item-f"_s;
        card.type = u"CREDIT"_s;
        card.creditLimit = 5000;
        QVERIFY(Database::replaceAccounts(card.itemId, {card}));

        BillRecord closed;
        closed.id = u"bill-oct"_s;
        closed.accountId = card.id;
        closed.closingDate = today.addDays(-20);
        closed.dueDate = today.addDays(-13);
        closed.totalAmount = 178.46;
        QVERIFY(Database::replaceBills(card.id, {closed}));

        const QDate purchased = today.addMonths(-7);
        auto installment = [&](int number, const QString &purchase, const QString &billId, double value) {
            TransactionRecord t;
            t.id = u"%1-%2"_s.arg(purchase).arg(number);
            t.sourceDate = purchased;
            t.date = billId.isEmpty() ? purchased.addMonths(number - 1) : today.addDays(-25);
            t.normalizedAmount = -value;
            t.status = billId.isEmpty() ? u"PENDING"_s : u"POSTED"_s;
            t.installmentNumber = number;
            t.totalInstallments = 10;
            t.purchaseDate = purchase;
            t.billId = billId;
            return t;
        };
        const QString magalu = purchased.toString(Qt::ISODate) + u"T12:56:17.000Z"_s;
        const QString other = purchased.toString(Qt::ISODate) + u"T18:00:00.000Z"_s; // another purchase the same day
        QVERIFY(Database::replaceTransactions(card.id,
                                              QDate(),
                                              {installment(7, magalu, u"bill-oct"_s, 178.46),
                                               installment(8, magalu, QString(), 178.46),
                                               installment(9, magalu, QString(), 178.46),
                                               installment(10, magalu, QString(), 178.46),
                                               installment(9, other, QString(), 50),
                                               installment(10, other, QString(), 50)}));

        // Only the next installment of each purchase is on the open bill.
        CardBill bill = computeCardBill(card.id, QDate(), QDate());
        QCOMPARE(bill.open, 178.46 + 50);
        QCOMPARE(bill.futureInstallments, 2 * 178.46 + 50);

        // By the bill they fall on: the next installment of each purchase on
        // the bill after the open one, Magalu's last one on the bill after that.
        const QDate openDue = today.addDays(20);
        const QList<FutureBill> later = futureInstallmentsByBill(card.id, QDate(), openDue);
        QCOMPARE(later.size(), 2);
        QCOMPARE(later.at(0).offset, 1);
        QCOMPARE(later.at(0).due, openDue.addMonths(1));
        QCOMPARE(later.at(0).amount, 178.46 + 50);
        QCOMPARE(later.at(0).count, 2);
        QCOMPARE(later.at(1).offset, 2);
        QCOMPARE(later.at(1).due, openDue.addMonths(2));
        QCOMPARE(later.at(1).amount, 178.46);
        QCOMPARE(later.at(1).count, 1);

        AccountsModel cards;
        cards.setType(u"CREDIT"_s);
        cards.reload();
        const QVariantList futureBills = cards.get(0).value(u"futureBills"_s).toList();
        QCOMPARE(futureBills.size(), 2);
        QCOMPARE(futureBills.at(0).toMap().value(u"amount"_s).toDouble(), 178.46 + 50);
        QCOMPARE(futureBills.at(1).toMap().value(u"count"_s).toInt(), 1);

        // A bill's transactions page lists what these sums count.
        TransactionsModel transactions;
        transactions.setAccountId(card.id);
        transactions.setBill(u"open"_s);
        transactions.reload();
        QCOMPARE(transactions.count(), 2);
        QCOMPARE(transactions.totalExpense(), 178.46 + 50);
        transactions.setBill(u"future"_s);
        transactions.reload();
        QCOMPARE(transactions.count(), 3);
        transactions.setBill(u"bill-oct"_s);
        transactions.reload();
        QCOMPARE(transactions.count(), 1);
        QCOMPARE(transactions.get(0).value(u"transactionId"_s).toString(), magalu + u"-7"_s);

        // The statement (the card's, or all accounts') leaves the installments
        // to come out: dated months ahead, they sat at its top and counted in
        // its totals.
        for (const QString &account : {card.id, QString()}) {
            transactions.setBill(QString());
            transactions.setAccountId(account);
            transactions.reload();
            QStringList ids;
            for (int i = 0; i < transactions.count(); ++i) {
                ids << transactions.get(i).value(u"transactionId"_s).toString();
            }
            ids.sort();
            QCOMPARE(ids, QStringList({magalu + u"-7"_s, magalu + u"-8"_s, other + u"-9"_s}));
            QCOMPARE(transactions.totalExpense(), 2 * 178.46 + 50);
        }
        transactions.setAccountId(card.id);

        // Every month total agrees with the statement: next month has the
        // other purchase's open installment (dated then), not Magalu's 9/10,
        // which is on the bill after the open one.
        const QDate nextMonth = today.addMonths(1);
        CashflowModel cashflow;
        cashflow.setEndMonth(nextMonth.toString(u"yyyy-MM"_s));
        cashflow.reload();
        QCOMPARE(cashflow.endExpense(), 50.0);
        CategorySpendModel categories;
        categories.setMonth(nextMonth.toString(u"yyyy-MM"_s));
        categories.reload();
        QCOMPARE(categories.total(), 50.0);
        for (const QDate &month : {today, nextMonth}) {
            TransactionsModel statement;
            statement.setMonth(month.toString(u"yyyy-MM"_s));
            statement.reload();
            cashflow.setEndMonth(month.toString(u"yyyy-MM"_s));
            cashflow.reload();
            QCOMPARE(cashflow.endExpense(), statement.totalExpense());
            if (month == today) {
                FinanceSummary::instance()->reload();
                QCOMPARE(FinanceSummary::instance()->monthExpenses(), statement.totalExpense());
            }
        }

        // The window goes by Pluggy's date: the installments it dates on the
        // purchase day survive a sync that does not reach that far back...
        QVERIFY(Database::replaceTransactions(card.id, today.addDays(-30), {}));
        QCOMPARE(computeCardBill(card.id, QDate(), QDate()).futureInstallments, 2 * 178.46 + 50);
        // ...and the card's window reaches back to the oldest pending row, so
        // a pending copy that comes back posted under another ID is dropped.
        QCOMPARE(cardRereadFrom(card.id, QDate(), QDate(), today), purchased);

        // Months ahead (installments to come) are not offered as the overview's month.
        FinanceSummary::instance()->reload();
        const QVariantList months = FinanceSummary::instance()->months();
        QVERIFY(!months.isEmpty());
        QCOMPARE(months.first().toMap().value(u"value"_s).toString(), today.toString(u"yyyy-MM"_s));
    }

    // allFutureInstallmentsFilter() runs its subquery only for the cards'
    // installment rows (a CASE: SQLite before 3.51 ran it for every row, 14 s
    // on a phone, #30), and must pick exactly the rows the expression it
    // replaced picked, NULLs included, and never be NULL itself.
    void futureInstallmentsFilterMatchesTheOldOne()
    {
        QVERIFY(Database::clearAll());
        const QDate today = QDate::currentDate();
        const QDate close = today.addDays(-10);
        AccountRecord withBills;
        withBills.id = u"fa"_s;
        withBills.itemId = u"item-fe"_s;
        withBills.type = u"CREDIT"_s;
        AccountRecord byCloseDate = withBills;
        byCloseDate.id = u"fb"_s;
        byCloseDate.closeDate = close;
        AccountRecord bank = withBills;
        bank.id = u"ba"_s;
        bank.type = u"BANK"_s;
        QVERIFY(Database::replaceAccounts(withBills.itemId, {withBills, byCloseDate, bank}));
        BillRecord closed;
        closed.id = u"bill-fa"_s;
        closed.accountId = withBills.id;
        closed.closingDate = close;
        closed.dueDate = close.addDays(7);
        closed.totalAmount = 100;
        QVERIFY(Database::replaceBills(withBills.id, {closed}));

        auto row = [&](const QString &id, const QDate &date, int number, int total, const QString &purchase, const QString &billId) {
            TransactionRecord t;
            t.id = id;
            t.date = date;
            t.sourceDate = date;
            t.normalizedAmount = -10;
            t.installmentNumber = number;
            t.totalInstallments = total;
            t.purchaseDate = purchase;
            t.billId = billId;
            return t;
        };
        const QString p1 = u"2026-01-05T10:00:00.000Z"_s;
        const QString p2 = u"2026-02-07T11:00:00.000Z"_s;
        const QString p3 = u"2026-03-09T12:00:00.000Z"_s;
        QVERIFY(Database::replaceTransactions(withBills.id,
                                              QDate(),
                                              {row(u"a3"_s, close.addDays(-5), 3, 6, p1, u"bill-fa"_s),
                                               row(u"a4"_s, today, 4, 6, p1, QString()),
                                               row(u"a5"_s, today.addMonths(1), 5, 6, p1, QString()),
                                               row(u"a6"_s, today.addMonths(2), 6, 6, p1, QString()),
                                               row(u"b1"_s, today, 1, 2, p2, QString()),
                                               row(u"b2"_s, today.addMonths(1), 2, 2, p2, QString()),
                                               row(u"single"_s, today, 0, 0, QString(), QString()),
                                               row(u"no-total"_s, today, 2, 3, p3, QString()),
                                               row(u"no-number"_s, today, 3, 3, p3, QString())}));
        QVERIFY(Database::replaceTransactions(byCloseDate.id,
                                              QDate(),
                                              {row(u"c1"_s, close.addDays(-3), 1, 4, p1, QString()),
                                               row(u"c2"_s, today, 2, 4, p1, QString()),
                                               row(u"c3"_s, today.addMonths(1), 3, 4, p1, QString()),
                                               row(u"c4"_s, today.addMonths(2), 4, 4, p1, QString()),
                                               row(u"c-before"_s, close.addDays(-1), 0, 0, p2, QString())}));
        QVERIFY(Database::replaceTransactions(bank.id, QDate(), {row(u"bank"_s, today, 2, 3, p1, QString())}));
        // What a cache could hold besides what the parser writes.
        QSqlQuery q(Database::connection());
        QVERIFY(q.exec(u"UPDATE transactions SET total_installments = NULL WHERE id = 'no-total'"_s));
        QVERIFY(q.exec(u"UPDATE transactions SET installment_number = NULL WHERE id = 'no-number'"_s));

        // The expression before #30, with the same rules for the two cards.
        const QString sub = u"(SELECT MIN(u.installment_number) FROM transactions u WHERE u.account_id = t.account_id"
                            " AND u.purchase_date = t.purchase_date AND u.total_installments = t.total_installments AND %1)"_s;
        const QString later = u"(t.total_installments > 1 AND COALESCE(t.purchase_date, '') <> '' AND t.installment_number > %1)"_s;
        const QString closeText = close.toString(Qt::ISODate);
        const QString old = u"COALESCE((t.account_id = 'fa' AND COALESCE(t.bill_id, '') = '' AND %1)"
                            " OR (t.account_id = 'fb' AND t.date > '%3' AND %2), 0)"_s.arg(later.arg(sub.arg(u"COALESCE(u.bill_id, '') = ''"_s)),
                                                                                        later.arg(sub.arg(u"u.date > '%1'"_s.arg(closeText))),
                                                                                        closeText);

        const CardBillFilter filter = allFutureInstallmentsFilter();
        auto ids = [&](const QString &where, const QVariantList &values) {
            QSqlQuery select(Database::connection());
            select.prepare(u"SELECT t.id FROM transactions t WHERE "_s + where + u" ORDER BY t.id"_s);
            for (const QVariant &value : values) {
                select.addBindValue(value);
            }
            QStringList found;
            if (select.exec()) {
                while (select.next()) {
                    found << select.value(0).toString();
                }
            }
            return found;
        };
        QCOMPARE(ids(filter.where, filter.values), QStringList({u"a5"_s, u"a6"_s, u"b2"_s, u"c3"_s, u"c4"_s}));
        QCOMPARE(ids(filter.where, filter.values), ids(old, {}));
        QCOMPARE(ids(u"NOT "_s + filter.where, filter.values), ids(u"NOT "_s + old, {}));
        QVERIFY(ids(u"("_s + filter.where + u") IS NULL"_s, filter.values).isEmpty());
    }

    // The statement's count, net and category filter, combined with the
    // month and the kind.
    void transactionFilters()
    {
        QVERIFY(Database::clearAll());
        const QDate today = QDate::currentDate();
        const QDate lastMonth = today.addMonths(-1);
        AccountRecord bank;
        bank.id = u"bank-f"_s;
        bank.itemId = u"item-tf"_s;
        bank.type = u"BANK"_s;
        QVERIFY(Database::replaceAccounts(bank.itemId, {bank}));

        int n = 0;
        auto tx = [&](const QDate &date, const QString &category, double amount) {
            TransactionRecord t;
            t.id = u"tf-%1"_s.arg(++n);
            t.accountId = bank.id;
            t.date = date;
            t.sourceDate = date;
            t.description = category;
            t.category = category;
            t.normalizedAmount = amount;
            t.status = u"POSTED"_s;
            return t;
        };
        QVERIFY(Database::replaceTransactions(bank.id,
                                              QDate(),
                                              {tx(today, u"Salary"_s, 5000),
                                               tx(today, u"Groceries"_s, -300),
                                               tx(today, u"Groceries"_s, -200),
                                               tx(lastMonth, u"Groceries"_s, -150),
                                               tx(today, u"Rent"_s, -1500),
                                               tx(today, u"Same person transfer"_s, -1000)}));
        QVERIFY(Database::detectInternalTransfers());

        TransactionsModel transactions;
        transactions.reload();
        // Every row is listed and counted; the transfer between own accounts
        // stays out of the totals.
        QCOMPARE(transactions.totalCount(), 6);
        QCOMPARE(transactions.totalIncome(), 5000.0);
        QCOMPARE(transactions.totalExpense(), 300.0 + 200 + 150 + 1500);
        QCOMPARE(transactions.net(), 5000.0 - 2150);

        QStringList categories;
        for (const QVariant &category : transactions.categories()) {
            categories << category.toMap().value(u"value"_s).toString();
        }
        QCOMPARE(categories, QStringList({u"Groceries"_s, u"Rent"_s, u"Salary"_s, u"Same person transfer"_s}));

        transactions.setCategory(u"Groceries"_s);
        transactions.reload();
        QCOMPARE(transactions.count(), 3);
        QCOMPARE(transactions.totalCount(), 3);
        QCOMPARE(transactions.net(), -650.0);
        // The category list does not shrink to the one picked.
        QCOMPARE(transactions.categories().size(), 4);

        transactions.setMonth(today.toString(u"yyyy-MM"_s));
        transactions.reload();
        QCOMPARE(transactions.totalCount(), 2);
        QCOMPARE(transactions.totalExpense(), 500.0);

        transactions.setCategory(QString());
        transactions.setKind(TransactionsModel::Income);
        transactions.reload();
        QCOMPARE(transactions.totalCount(), 1);
        QCOMPARE(transactions.net(), 5000.0);

        // The overview's month: 60% of the income kept; the pace only for
        // the current month, from its 7th day.
        CashflowModel cashflow;
        cashflow.reload();
        QCOMPARE(cashflow.endSavingsRate(), (5000.0 - 2000) / 5000);
        QCOMPARE(cashflow.endPaceProjection(), CashflowModel::paceProjection(2000, today));
        cashflow.setEndMonth(lastMonth.toString(u"yyyy-MM"_s));
        cashflow.reload();
        QCOMPARE(cashflow.endSavingsRate(), 0.0); // no income that month
        QCOMPARE(cashflow.endPaceProjection(), 0.0);
        QCOMPARE(CashflowModel::paceProjection(1000, QDate(2026, 12, 10)), 3100.0);
        QCOMPARE(CashflowModel::paceProjection(1000, QDate(2026, 12, 6)), 0.0);
        QCOMPARE(CashflowModel::paceProjection(1000, QDate(2027, 2, 7)), 1000.0 / 7 * 28);

        // Each category against the month before: Groceries went from 150
        // to 500; Rent spent nothing before (no change to show).
        CategorySpendModel spending;
        spending.reload();
        QCOMPARE(spending.count(), 2);
        QCOMPARE(spending.get(0).value(u"category"_s).toString(), u"Rent"_s);
        QVERIFY(spending.get(0).value(u"change"_s).isNull());
        QCOMPARE(spending.get(1).value(u"category"_s).toString(), u"Groceries"_s);
        QCOMPARE(spending.get(1).value(u"previousAmount"_s).toDouble(), 150.0);
        QCOMPARE(spending.get(1).value(u"change"_s).toDouble(), (500.0 - 150) / 150);
        // Folded into "Other" (no category of its own): the sums of both months.
        spending.setMaximumCategories(1);
        spending.reload();
        QCOMPARE(spending.count(), 1);
        QVERIFY(spending.get(0).value(u"category"_s).toString().isEmpty());
        QCOMPARE(spending.get(0).value(u"change"_s).toDouble(), (2000.0 - 150) / 150);

        FinanceSummary::instance()->reload();
        QCOMPARE(FinanceSummary::instance()->afterNextBills(),
                 FinanceSummary::instance()->totalCash() - FinanceSummary::instance()->nextBills());
    }

    // The current month so far is compared with the month before up to the
    // same day, a past month with the whole month before.
    void categoryChangeSamePeriod()
    {
        QVERIFY(Database::clearAll());
        const QDate today = QDate::currentDate();
        const QDate before = QDate(today.year(), today.month(), 1).addMonths(-1);
        const QDate sameDay = before.addDays(std::min(today.day(), before.daysInMonth()) - 1);
        const QDate lastDay = QDate(before.year(), before.month(), before.daysInMonth());
        AccountRecord bank;
        bank.id = u"bank-c"_s;
        bank.itemId = u"item-cc"_s;
        bank.type = u"BANK"_s;
        QVERIFY(Database::replaceAccounts(bank.itemId, {bank}));
        auto tx = [&](const QString &id, const QDate &date, double amount) {
            TransactionRecord t;
            t.id = id;
            t.accountId = bank.id;
            t.date = date;
            t.sourceDate = date;
            t.category = u"Groceries"_s;
            t.normalizedAmount = amount;
            t.status = u"POSTED"_s;
            return t;
        };
        QVERIFY(Database::replaceTransactions(bank.id,
                                              QDate(),
                                              {tx(u"c-now"_s, today, -300), tx(u"c-same"_s, sameDay, -100), tx(u"c-late"_s, lastDay, -500)}));
        // A card purchase and its partial refund: the refund lowers the
        // category's spending.
        AccountRecord card;
        card.id = u"card-c"_s;
        card.itemId = u"item-cc"_s;
        card.type = u"CREDIT"_s;
        QVERIFY(Database::replaceAccounts(card.itemId, {bank, card}));
        TransactionRecord purchase = tx(u"c-buy"_s, today, -200);
        purchase.accountId = card.id;
        TransactionRecord refund = tx(u"c-refund"_s, today, 50);
        refund.accountId = card.id;
        QVERIFY(Database::replaceTransactions(card.id, QDate(), {purchase, refund}));

        CategorySpendModel spending;
        spending.reload();
        QCOMPARE(spending.get(0).value(u"amount"_s).toDouble(), 300.0 + 200 - 50);
        // The row on the last day falls after today's day unless today is the
        // month's last day (or the month before is shorter).
        const double before_ = lastDay > sameDay ? 100.0 : 600.0;
        QCOMPARE(spending.get(0).value(u"previousAmount"_s).toDouble(), before_);
        QCOMPARE(spending.get(0).value(u"change"_s).toDouble(), (450.0 - before_) / before_);

        // The month before against the one before it: whole months.
        spending.setMonth(before.toString(u"yyyy-MM"_s));
        spending.reload();
        QCOMPARE(spending.get(0).value(u"amount"_s).toDouble(), 600.0);
        QVERIFY(spending.get(0).value(u"change"_s).isNull());
    }

    void billHistory()
    {
        // The change next to each bill.
        QCOMPARE(MoneyFormat::signedPercent(0.12), u"+12%"_s);
        QCOMPARE(MoneyFormat::signedPercent(-0.05), u"\u22125%"_s);

        QVERIFY(Database::clearAll());
        const QDate today = QDate::currentDate();
        AccountRecord card;
        card.id = u"card-h"_s;
        card.itemId = u"item-h"_s;
        card.type = u"CREDIT"_s;
        card.creditLimit = 5000;
        QVERIFY(Database::replaceAccounts(card.itemId, {card}));

        auto bill = [&card](const QString &id, int dueInDays, double total) {
            BillRecord b;
            b.id = id;
            b.accountId = card.id;
            b.dueDate = QDate::currentDate().addDays(dueInDays);
            b.closingDate = b.dueDate.addDays(-7);
            b.totalAmount = total;
            return b;
        };
        QVERIFY(Database::replaceBills(card.id, {bill(u"b1"_s, -73, 100), bill(u"b2"_s, -43, 150), bill(u"b3"_s, -13, 120)}));
        TransactionRecord open;
        open.id = u"open"_s;
        open.date = today.addDays(-3);
        open.normalizedAmount = -80;
        QVERIFY(Database::replaceTransactions(card.id, QDate(), {open}));

        // Newest first, each against the bill before it.
        BillsModel bills;
        bills.setAccountId(card.id);
        bills.reload();
        QCOMPARE(bills.count(), 3);
        QCOMPARE(bills.get(0).value(u"change"_s).toDouble(), 120.0 / 150 - 1);
        QCOMPARE(bills.get(1).value(u"change"_s).toDouble(), 0.5);
        QVERIFY(!bills.get(2).value(u"change"_s).isValid());

        const CardBill card0 = computeCardBill(card.id, QDate(), QDate());
        QCOMPARE(card0.lastTotal, 120.0);
        QCOMPARE(card0.previousTotal, 150.0);

        // The chart: the last closed bills oldest first, then the open one.
        // The first bar is still compared with the bill before it; the open
        // one is not compared (it grows until it closes).
        BillChartModel chart;
        chart.setAccountId(card.id);
        chart.setMonths(2);
        chart.reload();
        QCOMPARE(chart.count(), 3);
        QCOMPARE(chart.closedCount(), 2);
        QCOMPARE(chart.maxValue(), 150.0);
        QCOMPARE(chart.get(0).value(u"billId"_s).toString(), u"b2"_s);
        QCOMPARE(chart.get(0).value(u"change"_s).toDouble(), 0.5);
        QVERIFY(!chart.get(2).value(u"closingLabel"_s).toString().isEmpty());
        QCOMPARE(chart.get(1).value(u"closed"_s).toDouble(), 120.0);
        QCOMPARE(chart.get(1).value(u"open"_s).toDouble(), 0.0);
        QCOMPARE(chart.get(2).value(u"billId"_s).toString(), u"open"_s);
        QVERIFY(chart.get(2).value(u"isOpen"_s).toBool());
        QCOMPARE(chart.get(2).value(u"open"_s).toDouble(), 80.0);
        QCOMPARE(chart.get(2).value(u"closed"_s).toDouble(), 0.0);
        QVERIFY(!chart.get(2).value(u"change"_s).isValid());
        chart.setMonths(6);
        chart.reload();
        QCOMPARE(chart.closedCount(), 3);
        QVERIFY(!chart.get(0).value(u"change"_s).isValid());

        // The card row: how far the last bill's due date is, and its change.
        AccountsModel cards;
        cards.setType(u"CREDIT"_s);
        cards.reload();
        QCOMPARE(cards.get(0).value(u"lastBillDueIn"_s).toInt(), -13);
        QCOMPARE(cards.get(0).value(u"lastBillChange"_s).toDouble(), 120.0 / 150 - 1);
        QVERIFY(cards.get(0).value(u"futureBills"_s).toList().isEmpty());
    }

    void repairsInconsistentSchema()
    {
        // What happened during an update: user_version says 2, but an old
        // plasmashell recreated "transactions" without the new columns.
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase(u"QSQLITE"_s, u"sabotage"_s);
            raw.setDatabaseName(Paths::databaseFile());
            QVERIFY(raw.open());
            QSqlQuery q(raw);
            QVERIFY(q.exec(u"DROP TABLE transactions"_s));
            QVERIFY(q.exec(u"CREATE TABLE transactions (id TEXT PRIMARY KEY, account_id TEXT NOT NULL, date TEXT, amount REAL)"_s));
            q.finish();
            raw.close();
        }
        QSqlDatabase::removeDatabase(u"sabotage"_s);

        Database::closeThreadConnection();
        QSqlQuery columns(Database::connection()); // reopening runs the schema check
        QVERIFY(columns.exec(u"PRAGMA table_info(transactions)"_s));
        bool hasInternal = false;
        while (columns.next()) {
            hasInternal |= columns.value(1).toString() == "internal"_L1;
        }
        QVERIFY(hasInternal);

        TransactionRecord t;
        t.id = u"after-repair"_s;
        t.date = QDate::currentDate();
        QVERIFY(Database::replaceTransactions(u"some-account"_s, QDate(), {t}));
    }

    // Temporary files stay in memory (2 = MEMORY): on Android the temp
    // directories SQLite looks for cannot be written, and rebuilding a large
    // cache failed with "disk I/O error".
    void keepsTemporaryFilesInMemory()
    {
        Database::closeThreadConnection();
        QSqlQuery q(Database::connection());
        QVERIFY(q.exec(u"PRAGMA temp_store"_s));
        QVERIFY(q.next());
        QCOMPARE(q.value(0).toInt(), 2);
    }

    void accountsModelFilter()
    {
        QVERIFY(Database::clearAll());
        AccountRecord bank;
        bank.id = u"bank-1"_s;
        bank.itemId = u"item-a"_s;
        bank.type = u"BANK"_s;
        bank.name = u"Conta"_s;
        bank.raw = R"({"id":"bank-1"})";
        AccountRecord card;
        card.id = u"card-1"_s;
        card.itemId = u"item-a"_s;
        card.type = u"CREDIT"_s;
        card.name = u"Card"_s;
        QVERIFY(Database::replaceAccounts(u"item-a"_s, {bank, card}));

        // No type (null QString): every account. A null bind value made the
        // "no filter" test false and the old raw data page came out empty.
        AccountsModel all;
        all.reload();
        QCOMPARE(all.count(), 2);
        QCOMPARE(all.get(all.get(0).value(u"accountId"_s) == u"bank-1"_s ? 0 : 1).value(u"name"_s).toString(), u"Conta"_s);

        AccountsModel cards;
        cards.setType(u"CREDIT"_s);
        cards.reload();
        QCOMPARE(cards.count(), 1);
        QCOMPARE(cards.get(0).value(u"accountId"_s).toString(), u"card-1"_s);
    }

    void pluggyExport()
    {
        QVERIFY(Database::clearAll());
        AccountRecord card;
        card.id = u"card-1"_s;
        card.itemId = u"item-a"_s;
        card.type = u"CREDIT"_s;
        card.raw = compactJson({{u"id"_s, u"card-1"_s},
                                {u"itemId"_s, u"item-a"_s},
                                {u"type"_s, u"CREDIT"_s},
                                {u"balance"_s, 1234.5},
                                {u"bankData"_s, QJsonValue::Null},
                                {u"creditData"_s, QJsonObject{{u"creditLimit"_s, 5000}, {u"brand"_s, u"VISA"_s}, {u"isLimitFlexible"_s, false}}}});
        QVERIFY(Database::replaceAccounts(u"item-a"_s, {card}));

        TransactionRecord purchase;
        purchase.id = u"tx-1"_s;
        purchase.date = QDate(2026, 11, 15);
        purchase.raw = compactJson({{u"id"_s, u"tx-1"_s},
                                    {u"accountId"_s, u"card-1"_s},
                                    {u"description"_s, u"Loja \"Boa\", Centro\nSP"_s},
                                    {u"amount"_s, 159.2},
                                    {u"tags"_s, QJsonArray{u"a"_s, u"b"_s}},
                                    {u"creditCardMetadata"_s, QJsonObject{{u"installmentNumber"_s, 2}, {u"totalInstallments"_s, 6}}}});
        TransactionRecord bare; // no JSON kept: still listed, with its id and account
        bare.id = u"tx-2"_s;
        bare.date = QDate(2026, 11, 14);
        QVERIFY(Database::replaceTransactions(u"card-1"_s, QDate(), {bare, purchase}));

        BillRecord bill;
        bill.id = u"bill-1"_s;
        bill.accountId = u"card-1"_s;
        bill.raw = compactJson({{u"id"_s, u"bill-1"_s},
                                {u"totalAmount"_s, 0.1},
                                {u"financeCharges"_s,
                                 QJsonArray{QJsonObject{{u"type"_s, u"IOF"_s}, {u"amount"_s, 0.38}},
                                            QJsonObject{{u"type"_s, u"LATE_PAYMENT_FEE"_s},
                                                        {u"amount"_s, 12},
                                                        {u"additionalInfo"_s, QJsonObject{{u"days"_s, QJsonArray{1, 2}}}}}}}});
        BillRecord quiet; // an empty list: no "[]" column next to the child table
        quiet.id = u"bill-2"_s;
        quiet.accountId = u"card-1"_s;
        quiet.raw = compactJson({{u"id"_s, u"bill-2"_s}, {u"totalAmount"_s, 50}, {u"financeCharges"_s, QJsonArray()}});
        QVERIFY(Database::replaceBills(u"card-1"_s, {bill, quiet}));

        InvestmentRecord investment;
        investment.id = u"inv-1"_s;
        investment.itemId = u"item-a"_s;
        investment.raw = compactJson({{u"id"_s, u"inv-1"_s}, {u"lastMonthRate"_s, 0.0000001}, {u"balance"_s, 2.5e6}});
        QVERIFY(Database::replaceInvestments(u"item-a"_s, {investment}));

        const QList<PluggyExport::Table> tables = PluggyExport::tables();
        QStringList names;
        for (const PluggyExport::Table &table : tables) {
            names.append(table.name);
        }
        QCOMPARE(names, QStringList({u"items"_s, u"accounts"_s, u"transactions"_s, u"bills"_s, u"bills.financeCharges"_s, u"investments"_s, u"categories"_s}));
        auto table = [&tables, &names](const QString &name) {
            return tables.at(names.indexOf(name));
        };

        // Ids and links first, then every field by its path; null is empty.
        const PluggyExport::Table accounts = table(u"accounts"_s);
        QCOMPARE(accounts.columns,
                 QStringList({u"id"_s, u"itemId"_s, u"balance"_s, u"bankData"_s, u"creditData.brand"_s, u"creditData.creditLimit"_s,
                              u"creditData.isLimitFlexible"_s, u"type"_s}));
        QCOMPARE(accounts.rows, QList<QStringList>({{u"card-1"_s, u"item-a"_s, u"1234.5"_s, QString(), u"VISA"_s, u"5000"_s, u"false"_s, u"CREDIT"_s}}));

        // Newest first; lists of plain values stay JSON text.
        const PluggyExport::Table transactions = table(u"transactions"_s);
        QCOMPARE(transactions.columns,
                 QStringList({u"id"_s, u"accountId"_s, u"amount"_s, u"creditCardMetadata.installmentNumber"_s,
                              u"creditCardMetadata.totalInstallments"_s, u"description"_s, u"tags"_s}));
        QCOMPARE(transactions.rows.size(), 2);
        QCOMPARE(transactions.rows.at(0),
                 QStringList({u"tx-1"_s, u"card-1"_s, u"159.2"_s, u"2"_s, u"6"_s, u"Loja \"Boa\", Centro\nSP"_s, u"[\"a\",\"b\"]"_s}));
        QCOMPARE(transactions.rows.at(1), QStringList({u"tx-2"_s, u"card-1"_s, QString(), QString(), QString(), QString(), QString()}));

        // The bill object has no account id: it comes from the cache. Its list
        // of objects is a table of its own, linked by the bill's id.
        QCOMPARE(table(u"bills"_s).columns, QStringList({u"id"_s, u"accountId"_s, u"totalAmount"_s}));
        QCOMPARE(table(u"bills"_s).rows,
                 QList<QStringList>({{u"bill-1"_s, u"card-1"_s, u"0.1"_s}, {u"bill-2"_s, u"card-1"_s, u"50"_s}}));
        const PluggyExport::Table charges = table(u"bills.financeCharges"_s);
        QCOMPARE(charges.columns, QStringList({u"billId"_s, u"additionalInfo.days"_s, u"amount"_s, u"type"_s}));
        QCOMPARE(charges.rows,
                 QList<QStringList>({{u"bill-1"_s, QString(), u"0.38"_s, u"IOF"_s}, {u"bill-1"_s, u"[1,2]"_s, u"12"_s, u"LATE_PAYMENT_FEE"_s}}));

        // Plain notation, never 1e-07 or 2.5e+06.
        QCOMPARE(table(u"investments"_s).rows.at(0), QStringList({u"inv-1"_s, u"item-a"_s, u"2500000"_s, u"0.0000001"_s}));

        // RFC 4180 with a BOM: CRLF, quoted when needed, quotes doubled.
        const QByteArray csv = PluggyExport::csv(transactions);
        QVERIFY(csv.startsWith("\xEF\xBB\xBFid,accountId,amount,"));
        QVERIFY(csv.contains("\r\ntx-1,card-1,159.2,2,6,\"Loja \"\"Boa\"\", Centro\nSP\",\"[\"\"a\"\",\"\"b\"\"]\"\r\n"));
        QVERIFY(csv.endsWith("tx-2,card-1,,,,,\r\n"));

        // The .zip: a dated folder with every table and the read-me.
        QByteArray data = PluggyExport::zip(QDateTime(QDate(2026, 12, 2), QTime(10, 30)));
        QBuffer buffer(&data);
        KZip archive(&buffer);
        QVERIFY(archive.open(QIODevice::ReadOnly));
        const auto *folder = dynamic_cast<const KArchiveDirectory *>(archive.directory()->entry(u"saldo-pluggy-2026-12-02"_s));
        QVERIFY(folder);
        QStringList files = folder->entries();
        files.sort();
        QCOMPARE(files,
                 QStringList({u"README.txt"_s, u"accounts.csv"_s, u"bills.csv"_s, u"bills.financeCharges.csv"_s, u"categories.csv"_s, u"investments.csv"_s,
                              u"items.csv"_s, u"transactions.csv"_s}));
        QCOMPARE(folder->file(u"transactions.csv"_s)->data(), csv);
        QVERIFY(folder->file(u"README.txt"_s)->data().contains("transactions.csv"));
    }

    void recurringRhythms()
    {
        using Recurring::Rhythm;
        const QDate today(2026, 12, 3);
        const QDate last = today.addDays(-2);
        const struct {
            int days;
            int count;
            Rhythm rhythm;
        } cases[] = {
            {7, 4, Rhythm::Weekly},
            {14, 3, Rhythm::Biweekly},
            {0, 3, Rhythm::Monthly},
            {91, 2, Rhythm::Quarterly},
            {182, 2, Rhythm::Semiannual},
            {365, 2, Rhythm::Annual},
        };
        for (const auto &c : cases) {
            const auto r = detectOne(group(u"out|desc:x"_s, every(c.days, c.count, last, -50)), today);
            QVERIFY2(r, qPrintable(u"gap %1"_s.arg(c.days)));
            QCOMPARE(r->rhythm, c.rhythm);
            QCOMPARE(r->status, Recurring::Status::Active);
            QVERIFY(!r->income);
            // Calendar months are 30 or 31 days apart: nearly 1.
            QVERIFY2(r->confidence > 0.9, qPrintable(QString::number(r->confidence)));
        }
        // Below each rhythm's minimum number of charges: nothing.
        QVERIFY(!detectOne(group(u"k"_s, every(7, 3, last, -50)), today));
        QVERIFY(!detectOne(group(u"k"_s, every(14, 2, last, -50)), today));
        QVERIFY(!detectOne(group(u"k"_s, every(0, 2, last, -50)), today));
        // A gap that fits no rhythm (every 50 days): nothing.
        QVERIFY(!detectOne(group(u"k"_s, every(50, 5, last, -50)), today));

        // Income is recurring too, and the monthly amount follows the rhythm.
        const auto salary = detectOne(group(u"in|desc:salario"_s, every(0, 4, last, 5000)), today);
        QVERIFY(salary && salary->income);
        QCOMPARE(Recurring::monthlyAmount(120, Rhythm::Annual), 10.0);
        QCOMPARE(Recurring::monthlyAmount(30, Rhythm::Quarterly), 10.0);
        QCOMPARE(Recurring::monthlyAmount(12, Rhythm::Weekly), 52.0);
    }

    void recurringConfidence()
    {
        const QDate today(2026, 12, 3);
        // Monthly on the dot, the amount varying (an electricity bill): the
        // dates carry it.
        const auto bill = detectOne(group(u"k"_s,
                                          {{QDate(2026, 8, 10), -160},
                                           {QDate(2026, 9, 10), -290},
                                           {QDate(2026, 10, 10), -210},
                                           {QDate(2026, 11, 10), -180}}),
                                    today);
        QVERIFY(bill);
        QVERIFY2(bill->confidence > 0.8 && bill->confidence < 1, qPrintable(QString::number(bill->confidence)));
        // Once a month on any day, any amount (a bookstore): below 0.40.
        QVERIFY(!detectOne(group(u"k"_s,
                                 {{QDate(2026, 7, 4), -45},
                                  {QDate(2026, 8, 19), -120},
                                  {QDate(2026, 9, 8), -80},
                                  {QDate(2026, 10, 21), -150},
                                  {QDate(2026, 11, 9), -60}}),
                           today));
        // About monthly on average, but scattered dates and amounts: below 0.40.
        QVERIFY(!detectOne(group(u"k"_s,
                                 {{QDate(2026, 7, 1), -20},
                                  {QDate(2026, 7, 4), -400},
                                  {QDate(2026, 8, 28), -35},
                                  {QDate(2026, 9, 2), -250},
                                  {QDate(2026, 11, 1), -90}}),
                           today));
    }

    void recurringSalaryInTwoParts()
    {
        // Paid on the 5th and the 20th (a weekend moving some days): two
        // monthly ones, not one every two weeks.
        const QDate today(2026, 12, 3);
        QList<std::pair<QDate, double>> charges;
        for (int m = 6; m <= 11; ++m) {
            charges.append({QDate(2026, m, m == 9 ? 4 : 5), 4000});
            charges.append({QDate(2026, m, m == 7 ? 21 : 20), 3000});
        }
        QList<Recurring::Recurrence> found = Recurring::detect({group(u"in|desc:salario"_s, charges)}, today);
        QCOMPARE(found.size(), 2);
        std::sort(found.begin(), found.end(), [](const auto &a, const auto &b) {
            return a.key < b.key;
        });
        QCOMPARE(found.at(0).key, u"in|desc:salario#1"_s);
        QCOMPARE(found.at(0).rhythm, Recurring::Rhythm::Monthly);
        QCOMPARE(found.at(0).amount, 4000.0);
        QCOMPARE(found.at(0).next, QDate(2026, 12, 5));
        QCOMPARE(found.at(1).key, u"in|desc:salario#2"_s);
        QCOMPARE(found.at(1).amount, 3000.0);
        QCOMPARE(found.at(1).next, QDate(2026, 12, 20));

        // Every two weeks drifts across the month: one, biweekly.
        const auto biweekly = detectOne(group(u"k"_s, every(14, 12, today.addDays(-3), 300)), today);
        QVERIFY(biweekly);
        QCOMPARE(biweekly->rhythm, Recurring::Rhythm::Biweekly);
    }

    void recurringNextDate()
    {
        using Recurring::Rhythm;
        // Calendar months keeping the day: the 31st comes back after February.
        QCOMPARE(Recurring::nextDate(QDate(2027, 1, 31), 31, Rhythm::Monthly), QDate(2027, 2, 28));
        QCOMPARE(Recurring::nextDate(QDate(2027, 2, 28), 31, Rhythm::Monthly), QDate(2027, 3, 31));
        QCOMPARE(Recurring::nextDate(QDate(2026, 11, 30), 31, Rhythm::Quarterly), QDate(2027, 2, 28));
        QCOMPARE(Recurring::nextDate(QDate(2026, 3, 15), 15, Rhythm::Annual), QDate(2027, 3, 15));
        QCOMPARE(Recurring::nextDate(QDate(2026, 12, 1), 1, Rhythm::Weekly), QDate(2026, 12, 8));
        // The usual day wins over a late charge.
        const auto r = detectOne(group(u"k"_s,
                                       {{QDate(2026, 8, 31), -10},
                                        {QDate(2026, 9, 30), -10},
                                        {QDate(2026, 10, 31), -10},
                                        {QDate(2026, 12, 1), -10}}),
                                 QDate(2026, 12, 3));
        QVERIFY(r);
        QCOMPARE(r->next, QDate(2026, 12, 31));
        // Two days as common: the more recent one.
        const auto tie = detectOne(group(u"k"_s,
                                         {{QDate(2026, 7, 5), -10},
                                          {QDate(2026, 8, 5), -10},
                                          {QDate(2026, 9, 6), -10},
                                          {QDate(2026, 10, 6), -10},
                                          {QDate(2026, 11, 7), -10}}),
                                   QDate(2026, 12, 3));
        QVERIFY(tie);
        QCOMPARE(tie->next, QDate(2026, 12, 6));
    }

    void recurringStatus()
    {
        const QDate today(2026, 12, 3);
        auto status = [&](int daysSinceLast) {
            return detectOne(group(u"k"_s, every(0, 4, today.addDays(-daysSinceLast), -10)), today)->status;
        };
        QCOMPARE(status(10), Recurring::Status::Active);
        QCOMPARE(status(45), Recurring::Status::Active);
        QCOMPARE(status(50), Recurring::Status::Late);
        QCOMPARE(status(66), Recurring::Status::Late);
        QCOMPARE(status(70), Recurring::Status::Stopped);
    }

    void recurringPriceIncrease()
    {
        const QDate today(2026, 12, 3);
        auto previous = [&](const QList<double> &amounts) {
            QList<std::pair<QDate, double>> charges;
            for (int i = 0; i < amounts.size(); ++i) {
                charges.append({QDate(2026, 12, 1).addMonths(i - int(amounts.size()) + 1), amounts.at(i)});
            }
            return detectOne(group(u"k"_s, charges), today)->previousAmount;
        };
        // Two equal charges, then a higher one: from 39,90 to 44,90.
        QCOMPARE(previous({-39.90, -39.90, -39.90, -44.90}), -39.90);
        QCOMPARE(previous({-39.90, -39.90, -44.90, -44.90}), -39.90);
        // An old increase, a decrease, a varying bill, a single earlier charge: none.
        QCOMPARE(previous({-39.90, -39.90, -44.90, -44.90, -44.90}), 0.0);
        QCOMPARE(previous({-44.90, -44.90, -39.90}), 0.0);
        QCOMPARE(previous({-160, -175, -190, -210}), 0.0);
        QCOMPARE(previous({-30, -39.90, -44.90}), 0.0);
    }

    void recurringGrouping()
    {
        QCOMPARE(Recurring::normalizedDescription(u"NETFLIX.COM 12/03"_s), u"netflix com"_s);
        QCOMPARE(Recurring::normalizedDescription(u"Netflix.com  15/04"_s), u"netflix com"_s);
        QCOMPARE(Recurring::normalizedDescription(u"Energia Elétrica"_s), u"energia eletrica"_s);
        // The document wins over the description; in and out are apart.
        QCOMPARE(Recurring::groupKey(u"12.345.678/0001-90"_s, u"Academia"_s, false), u"out|doc:12345678000190"_s);
        QCOMPARE(Recurring::groupKey(QString(), u"Academia"_s, true), u"in|desc:academia"_s);
        QVERIFY(Recurring::groupKey(QString(), u"123"_s, false).isEmpty());
    }

    // From the cache: installments never become a recurrence, and what the
    // user marks "not recurring" stays so after the cache is cleared.
    void recurringFromDatabase()
    {
        QVERIFY(Database::clearAll());
        const QDate today = QDate::currentDate();
        AccountRecord card;
        card.id = u"card-r"_s;
        card.itemId = u"item-r"_s;
        card.type = u"CREDIT"_s;
        QVERIFY(Database::replaceAccounts(card.itemId, {card}));
        QList<TransactionRecord> list;
        auto tx = [&](const QString &id, const QDate &date, const QString &description, double amount) {
            TransactionRecord t;
            t.id = id;
            t.accountId = card.id;
            t.date = date;
            t.sourceDate = date;
            t.description = description;
            t.category = u"Video streaming"_s;
            t.normalizedAmount = amount;
            t.status = u"POSTED"_s;
            return t;
        };
        for (int i = 0; i < 5; ++i) {
            const QDate day = today.addMonths(-i).addDays(-1);
            list.append(tx(u"r-stream-%1"_s.arg(i), day, u"STREAMING %1/%2"_s.arg(day.day()).arg(day.month()), i < 2 ? -44.90 : -39.90));
            TransactionRecord installment = tx(u"r-inst-%1"_s.arg(i), day, u"Loja Tech"_s, -549.90);
            installment.installmentNumber = 5 - i;
            installment.totalInstallments = 10;
            list.append(installment);
            // A refund into the card every month is no recurring income.
            list.append(tx(u"r-refund-%1"_s.arg(i), day, u"Estorno"_s, 10));
        }
        QVERIFY(Database::replaceTransactions(card.id, QDate(), list));

        const QList<Recurring::Recurrence> found = Recurring::fromDatabase(today);
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().key, u"out|desc:streaming"_s);
        QCOMPARE(found.first().previousAmount, -39.90);

        RecurringModel model;
        model.reload();
        QCOMPARE(model.count(), 1);
        QCOMPARE(model.expenseCount(), 1);
        QCOMPARE(model.monthlyExpenses(), 44.90);
        QCOMPARE(model.get(0).value(u"previousAmount"_s).toDouble(), -39.90);
        QCOMPARE(model.get(0).value(u"change"_s).toDouble(), (44.90 - 39.90) / 39.90);

        model.setRecurring(u"out|desc:streaming"_s, false);
        QVERIFY(Database::clearAll());
        QVERIFY(Database::replaceAccounts(card.itemId, {card}));
        QVERIFY(Database::replaceTransactions(card.id, QDate(), list));
        QCOMPARE(Database::notRecurringKeys(), QStringList{u"out|desc:streaming"_s});
        model.reload();
        QCOMPARE(model.count(), 0);
        QCOMPARE(model.hiddenCount(), 1);
        QCOMPARE(model.monthlyExpenses(), 0.0);
        model.setShowHidden(true);
        model.reload();
        QCOMPARE(model.count(), 1);
        QVERIFY(model.get(0).value(u"hidden"_s).toBool());

        model.setRecurring(u"out|desc:streaming"_s, true);
        QVERIFY(Database::notRecurringKeys().isEmpty());

        // Switched off (it ended): inactive, out of the totals, kept when the
        // cache is cleared. Switched on again, it is what the dates say, so
        // the choice goes.
        model.setShowHidden(false);
        model.reload();
        QVERIFY(model.get(0).value(u"active"_s).toBool());
        model.setActive(u"out|desc:streaming"_s, false);
        QCOMPARE(Database::recurringChoices().size(), 1);
        QVERIFY(Database::clearAll());
        QVERIFY(Database::replaceAccounts(card.itemId, {card}));
        QVERIFY(Database::replaceTransactions(card.id, QDate(), list));
        model.reload();
        QCOMPARE(model.count(), 1);
        QVERIFY(!model.get(0).value(u"active"_s).toBool());
        QCOMPARE(model.get(0).value(u"status"_s).toString(), u"stopped"_s);
        QCOMPARE(model.expenseCount(), 0);
        QCOMPARE(model.monthlyExpenses(), 0.0);
        model.setActive(u"out|desc:streaming"_s, true);
        QVERIFY(Database::recurringChoices().isEmpty());
    }

    // The "active" switch over the dates, until a newer charge comes.
    void recurringChoices()
    {
        using Recurring::Status;
        const QDate today(2026, 12, 15);
        auto monthly = [&](int daysSinceLast) {
            return *detectOne(group(u"k"_s, every(0, 4, today.addDays(-daysSinceLast), -10)), today);
        };
        const Recurring::Recurrence active = monthly(10);
        QCOMPARE(active.status, Status::Active);

        QList<Recurring::Recurrence> list{active};
        Recurring::applyChoices(list, {{u"k"_s, {false, active.last}}});
        QCOMPARE(list.first().status, Status::Stopped);
        QVERIFY(list.first().chosen);
        QVERIFY(Recurring::activeByDates(list.first()));

        // Charged again after it was switched off: active by itself.
        list = {active};
        Recurring::applyChoices(list, {{u"k"_s, {false, active.last.addMonths(-1)}}});
        QCOMPARE(list.first().status, Status::Active);
        QVERIFY(!list.first().chosen);

        // Switched on while active: nothing to change.
        list = {active};
        Recurring::applyChoices(list, {{u"k"_s, {true, active.last}}});
        QCOMPARE(list.first().status, Status::Active);
        QVERIFY(!list.first().chosen);

        // Switched on after it stopped: counted again, late.
        const Recurring::Recurrence stopped = monthly(90);
        QCOMPARE(stopped.status, Status::Stopped);
        list = {stopped};
        Recurring::applyChoices(list, {{u"k"_s, {true, stopped.last}}});
        QCOMPARE(list.first().status, Status::Late);
        QVERIFY(!Recurring::activeByDates(list.first()));

        // Another recurrence's choice changes nothing.
        list = {active};
        Recurring::applyChoices(list, {{u"other"_s, {false, active.last}}});
        QCOMPARE(list.first().status, Status::Active);
    }

    // The demo is made again on another day (or by another version), never
    // left dated from the day it was first made.
    void demoMadeAgainEachDay()
    {
        QVERIFY(Database::clearAll());
        const QDate today = QDate::currentDate();
        QVERIFY(Database::refreshDemo(today));
        QVERIFY(!Database::isEmpty());
        QVERIFY(!Database::refreshDemo(today));
        QVERIFY(Database::refreshDemo(today.addDays(1)));
        QVERIFY(!Database::refreshDemo(today.addDays(1)));
        // The demo's own "not recurring" (user data) is not this test's.
        for (const QString &key : Database::notRecurringKeys()) {
            Database::setNotRecurring(key, false);
        }
        QVERIFY(Database::clearAll());
    }

    void removeItems()
    {
        QVERIFY(Database::removeItemsNotIn({}));
        QVERIFY(Database::isEmpty());
    }
};

QTEST_GUILESS_MAIN(CoreTest)
#include "coretest.moc"
