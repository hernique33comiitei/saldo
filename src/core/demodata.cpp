// SPDX-License-Identifier: MIT
#include "demodata.h"

#include "database.h"
#include "pluggyparser.h"
#include "recurring.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QSqlQuery>

#include <cmath>

using namespace Qt::StringLiterals;

namespace
{
// Each record also carries the object as Pluggy would send it (the keys
// PluggyParser reads), so the demo's data export has something to write.
QString pluggyDay(const QDate &date)
{
    return date.toString(Qt::ISODate) + u"T00:00:00.000Z"_s;
}

QByteArray compact(const QJsonObject &json)
{
    return QJsonDocument(json).toJson(QJsonDocument::Compact);
}

ItemRecord withRaw(ItemRecord item)
{
    item.raw = compact({
        {u"id"_s, item.id},
        {u"connector"_s, QJsonObject{{u"name"_s, item.connectorName}, {u"type"_s, u"PERSONAL_BANK"_s}, {u"country"_s, u"BR"_s}}},
        {u"status"_s, item.status},
        {u"executionStatus"_s, item.executionStatus},
        {u"lastUpdatedAt"_s, item.lastUpdatedAt.toString(Qt::ISODateWithMs)},
        {u"consentExpiresAt"_s, item.consentExpiresAt.toString(Qt::ISODateWithMs)},
        {u"nextAutoSyncAt"_s, item.nextAutoSyncAt.toString(Qt::ISODateWithMs)},
        {u"error"_s, QJsonValue::Null},
    });
    return item;
}

QList<TransactionRecord> withRaw(QList<TransactionRecord> transactions, const QString &accountId)
{
    for (TransactionRecord &t : transactions) {
        QJsonObject json{
            {u"id"_s, t.id},
            {u"accountId"_s, accountId},
            {u"date"_s, pluggyDay(t.sourceDate.isValid() ? t.sourceDate : t.date)},
            {u"description"_s, t.description},
            {u"amount"_s, t.amount},
            {u"currencyCode"_s, t.currency},
            {u"category"_s, t.category},
            {u"type"_s, t.type},
            {u"status"_s, t.status},
        };
        if (t.totalInstallments > 0 || !t.billId.isEmpty()) {
            QJsonObject card;
            if (t.totalInstallments > 0) {
                card.insert(u"installmentNumber"_s, t.installmentNumber);
                card.insert(u"totalInstallments"_s, t.totalInstallments);
                card.insert(u"purchaseDate"_s, t.purchaseDate);
            }
            if (!t.billId.isEmpty()) {
                card.insert(u"billId"_s, t.billId);
            }
            json.insert(u"creditCardMetadata"_s, card);
        }
        t.raw = compact(json);
    }
    return transactions;
}

QList<BillRecord> withRaw(QList<BillRecord> bills)
{
    for (BillRecord &bill : bills) {
        QJsonArray charges;
        if (bill.totalAmount > 1000) {
            charges.append(QJsonObject{{u"type"_s, u"IOF"_s}, {u"amount"_s, 0.38}, {u"currencyCode"_s, u"BRL"_s}});
        }
        bill.raw = compact({
            {u"id"_s, bill.id},
            {u"dueDate"_s, pluggyDay(bill.dueDate)},
            {u"billClosingDate"_s, pluggyDay(bill.closingDate)},
            {u"totalAmount"_s, bill.totalAmount},
            {u"totalAmountCurrencyCode"_s, bill.currency},
            {u"minimumPaymentAmount"_s, bill.minimumPayment},
            {u"allowsInstallments"_s, true},
            {u"financeCharges"_s, charges},
        });
    }
    return bills;
}

InvestmentRecord withRaw(InvestmentRecord r)
{
    r.raw = compact({
        {u"id"_s, r.id},
        {u"itemId"_s, r.itemId},
        {u"name"_s, r.name},
        {u"type"_s, r.type},
        {u"subtype"_s, r.subtype},
        {u"currencyCode"_s, r.currency},
        {u"status"_s, r.status},
        {u"institution"_s, QJsonObject{{u"name"_s, r.institution}}},
        {u"balance"_s, r.balance},
        {u"amount"_s, r.amount},
        {u"amountProfit"_s, r.amountProfit},
        {u"lastTwelveMonthsRate"_s, r.lastTwelveMonthsRate},
        {u"dueDate"_s, pluggyDay(r.dueDate)},
    });
    return r;
}

CategoryRecord withRaw(CategoryRecord c)
{
    c.raw = compact({
        {u"id"_s, c.id},
        {u"description"_s, c.description},
        {u"descriptionTranslated"_s, c.descriptionTranslated},
        {u"parentId"_s, c.parentId.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(c.parentId)},
        {u"parentDescription"_s, c.parentDescription.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(c.parentDescription)},
    });
    return c;
}

AccountRecord withRaw(AccountRecord a)
{
    QJsonObject json{
        {u"id"_s, a.id},
        {u"itemId"_s, a.itemId},
        {u"type"_s, a.type},
        {u"subtype"_s, a.subtype},
        {u"name"_s, a.name},
        {u"number"_s, a.number},
        {u"balance"_s, a.balance},
        {u"currencyCode"_s, a.currency},
    };
    if (a.hasCredit) {
        json.insert(u"creditData"_s,
                    QJsonObject{
                        {u"level"_s, a.level},
                        {u"brand"_s, a.brand},
                        {u"balanceCloseDate"_s, a.closeDate.toString(Qt::ISODate)},
                        {u"balanceDueDate"_s, a.dueDate.toString(Qt::ISODate)},
                        {u"availableCreditLimit"_s, a.availableCreditLimit},
                        {u"creditLimit"_s, a.creditLimit},
                        {u"minimumPayment"_s, a.minimumPayment},
                        {u"holderType"_s, a.holderType},
                        {u"status"_s, u"ACTIVE"_s},
                    });
    }
    a.raw = compact(json);
    return a;
}

struct Spend {
    QString description;
    QString category;
    double min;
    double max;
    int perMonth;
    int day = 0; // a subscription, charged on this day of every month
};

double money(QRandomGenerator &random, double min, double max)
{
    return std::round((min + random.generateDouble() * (max - min)) * 100.0) / 100.0;
}

TransactionRecord tx(const QString &id, const QString &accountType, const QDate &date, const QString &description, const QString &category, double amount)
{
    TransactionRecord t;
    t.id = id;
    t.date = date;
    t.description = description;
    t.category = category;
    t.amount = amount;
    t.normalizedAmount = PluggyParser::normalizedAmount(accountType, amount);
    t.currency = u"BRL"_s;
    t.status = date > QDate::currentDate().addDays(-2) ? u"PENDING"_s : u"POSTED"_s;
    t.type = amount < 0 ? u"DEBIT"_s : u"CREDIT"_s;
    return t;
}
}

QStringList DemoData::itemIds()
{
    return {u"0f9c2f5e-3c1a-4d1e-9a51-6f7d1b8e4a01"_s, u"0f9c2f5e-3c1a-4d1e-9a51-6f7d1b8e4a02"_s};
}

bool DemoData::populate()
{
    QRandomGenerator random(20261121);
    const QDate today = QDate::currentDate();
    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QString bankItem = itemIds().at(0);
    const QString cardItem = itemIds().at(1);

    Database::clearAll();

    // Connections
    for (const auto &[id, name] : {std::pair{bankItem, u"Banco Exemplo"_s}, std::pair{cardItem, u"Cartões Exemplo"_s}}) {
        ItemRecord item;
        item.id = id;
        item.connectorName = name;
        item.status = u"UPDATED"_s;
        item.executionStatus = u"SUCCESS"_s;
        item.lastUpdatedAt = now.addSecs(-3 * 3600);
        item.nextAutoSyncAt = now.addSecs(21 * 3600);
        item.consentExpiresAt = now.addDays(290);
        Database::upsertItem(withRaw(item));
    }

    // Accounts
    AccountRecord checking;
    checking.id = u"demo-checking"_s;
    checking.itemId = bankItem;
    checking.type = u"BANK"_s;
    checking.subtype = u"CHECKING_ACCOUNT"_s;
    checking.name = u"Conta Corrente"_s;
    checking.number = u"0001/12345-6"_s;
    checking.currency = u"BRL"_s;
    checking.balance = 8420.55;

    AccountRecord savings = checking;
    savings.id = u"demo-savings"_s;
    savings.subtype = u"SAVINGS_ACCOUNT"_s;
    savings.name = u"Poupança"_s;
    savings.number = u"0001/12345-7"_s;
    savings.balance = 15230.10;

    AccountRecord platinum;
    platinum.id = u"demo-card-platinum"_s;
    platinum.itemId = cardItem;
    platinum.type = u"CREDIT"_s;
    platinum.subtype = u"CREDIT_CARD"_s;
    platinum.name = u"Mastercard Platinum"_s;
    platinum.number = u"4821"_s;
    platinum.currency = u"BRL"_s;
    platinum.hasCredit = true;
    platinum.brand = u"MASTERCARD"_s;
    platinum.level = u"PLATINUM"_s;
    platinum.holderType = u"MAIN"_s;
    platinum.creditLimit = 12000;
    platinum.availableCreditLimit = 7349.62;
    platinum.balance = 3210.40;
    platinum.minimumPayment = 481.56;
    // Like Pluggy, creditData dates are those of the LAST CLOSED bill.
    platinum.closeDate = QDate(today.year(), today.month(), 3);
    if (platinum.closeDate >= today) {
        platinum.closeDate = platinum.closeDate.addMonths(-1);
    }
    platinum.dueDate = platinum.closeDate.addDays(7);

    AccountRecord gold = platinum;
    gold.id = u"demo-card-gold"_s;
    gold.name = u"Visa Gold"_s;
    gold.number = u"1937"_s;
    gold.brand = u"VISA"_s;
    gold.level = u"GOLD"_s;
    gold.creditLimit = 5000;
    gold.availableCreditLimit = 4102.30;
    gold.balance = 897.70;
    gold.minimumPayment = 134.65;
    gold.closeDate = QDate(today.year(), today.month(), 13);
    if (gold.closeDate >= today) {
        gold.closeDate = gold.closeDate.addMonths(-1);
    }
    gold.dueDate = gold.closeDate.addDays(7);

    Database::replaceAccounts(bankItem, {withRaw(checking), withRaw(savings)});
    Database::replaceAccounts(cardItem, {withRaw(platinum), withRaw(gold)});

    // Transactions: six months of salary, bills and everyday spending.
    const QDate from = QDate(today.year(), today.month(), 1).addMonths(-5);
    QList<TransactionRecord> checkingTx;
    QList<TransactionRecord> savingsTx{tx(u"demo-tx-0"_s, u"BANK"_s, from.addDays(20), u"Rendimento"_s, u"Interest"_s, 98.40)};
    QList<TransactionRecord> platinumTx;
    QList<TransactionRecord> goldTx;
    int n = 0;
    auto nextId = [&n]() {
        return u"demo-tx-%1"_s.arg(++n);
    };

    const QList<Spend> cardSpend = {
        {u"Supermercado Bom Preço"_s, u"Groceries"_s, 80, 420, 5},
        {u"Restaurante Sabor da Casa"_s, u"Food and drinks"_s, 35, 160, 6},
        {u"App de Delivery"_s, u"Food and drinks"_s, 28, 95, 5},
        {u"Posto Avenida"_s, u"Gas stations"_s, 120, 260, 2},
        {u"Corrida App"_s, u"Taxi and ride-hailing"_s, 14, 48, 6},
        {u"Loja Online"_s, u"Online shopping"_s, 60, 540, 2},
        {u"Farmácia Central"_s, u"Pharmacy"_s, 25, 140, 2},
        {u"Cinema Shopping"_s, u"Entertainment"_s, 40, 120, 1},
    };
    const QList<Spend> goldSpend = {
        {u"Streaming de Vídeo"_s, u"Video streaming"_s, 39.90, 39.90, 1, 7},
        {u"Streaming de Música"_s, u"Music streaming"_s, 21.90, 21.90, 1, 12},
        {u"Academia Movimento"_s, u"Gyms and fitness centers"_s, 119.90, 119.90, 1, 3},
        {u"Livraria Página"_s, u"Bookstore"_s, 45, 180, 1},
    };
    // The video streaming got dearer last month: the recurring page's price
    // increase ("from R$ 39,90 to R$ 44,90").
    const QDate dearerFrom = QDate(today.year(), today.month(), 1).addMonths(-1);

    // Card spending starts after each card's first closing in the period, so
    // its oldest bill covers a whole cycle: one made of the period's first
    // three days alone came out at R$ 41,74, and the next one at "+9.946%".
    auto firstClosing = [&from](const AccountRecord &card) {
        const QDate closing(from.year(), from.month(), qMin(card.closeDate.day(), from.daysInMonth()));
        return closing < from ? closing.addMonths(1) : closing;
    };
    const QDate platinumFrom = firstClosing(platinum);
    const QDate goldFrom = firstClosing(gold);

    for (QDate month = from; month <= today; month = month.addMonths(1)) {
        const int days = month.daysInMonth();
        auto day = [&](int d) {
            return QDate(month.year(), month.month(), qMin(d, days));
        };
        auto addIfPast = [&](QList<TransactionRecord> &list, const TransactionRecord &t, const QDate &after = QDate()) {
            if (t.date <= today && (!after.isValid() || t.date > after)) {
                list.append(t);
            }
        };

        addIfPast(checkingTx, tx(nextId(), u"BANK"_s, day(5), u"Salário Empresa Exemplo"_s, u"Salary"_s, 9850.00));
        addIfPast(checkingTx, tx(nextId(), u"BANK"_s, day(8), u"Aluguel"_s, u"Rent"_s, -2650.00));
        addIfPast(checkingTx, tx(nextId(), u"BANK"_s, day(10), u"Energia Elétrica"_s, u"Electricity"_s, -money(random, 160, 290)));
        addIfPast(checkingTx, tx(nextId(), u"BANK"_s, day(12), u"Internet Fibra"_s, u"Internet"_s, -119.90));
        addIfPast(checkingTx, tx(nextId(), u"BANK"_s, day(15), u"Pix recebido"_s, u"Transfer - PIX"_s, money(random, 50, 400)));
        addIfPast(checkingTx, tx(nextId(), u"BANK"_s, day(16), u"Aplicação CDB"_s, u"Fixed income"_s, -1000.00));
        // PIX from checking to savings: a transfer between own accounts.
        const QDate savingDay = day(20);
        if (savingDay <= today) {
            checkingTx.append(tx(nextId(), u"BANK"_s, savingDay, u"Pix enviado - Poupança"_s, u"Transfer - PIX"_s, -500.00));
            savingsTx.append(tx(nextId(), u"BANK"_s, savingDay, u"Pix recebido - Conta Corrente"_s, u"Transfer - PIX"_s, 500.00));
        }

        for (const Spend &spend : cardSpend) {
            for (int i = 0; i < spend.perMonth; ++i) {
                // The amount first, then the day: the order GCC drew them in
                // as arguments of one call, which made the demo's numbers
                // (Clang, on Android, went the other way).
                const double amount = money(random, spend.min, spend.max);
                const int purchaseDay = 1 + random.bounded(days);
                addIfPast(platinumTx, tx(nextId(), u"CREDIT"_s, day(purchaseDay), spend.description, spend.category, amount), platinumFrom);
            }
        }
        for (const Spend &spend : goldSpend) {
            // The random draws happen for subscriptions too, so the rest of
            // the demo stays the same (amount first, as above).
            double amount = money(random, spend.min, spend.max);
            const int randomDay = 3 + random.bounded(20);
            if (spend.category == "Video streaming"_L1 && month >= dearerFrom) {
                amount = 44.90;
            }
            addIfPast(goldTx,
                      tx(nextId(), u"CREDIT"_s, day(spend.day > 0 ? spend.day : randomDay), spend.description, spend.category, amount),
                      goldFrom);
        }
    }

    // An installment purchase. Like some real cards, the installments still to
    // come are listed too: pending, no bill, dated (by Pluggy) on the purchase
    // day, which the parser moves to each installment's own month.
    const QDate purchased = from.addDays(17);
    for (int i = 0; i < 10; ++i) {
        TransactionRecord t = tx(nextId(), u"CREDIT"_s, purchased.addMonths(i), u"Notebook Loja Tech"_s, u"Electronics"_s, 549.90);
        t.installmentNumber = i + 1;
        t.totalInstallments = 10;
        t.purchaseDate = purchased.toString(Qt::ISODate) + u"T14:32:10.000Z"_s;
        if (t.date > today) {
            t.status = u"PENDING"_s;
            t.sourceDate = purchased;
        }
        platinumTx.append(t);
    }

    // Purchases up to the last closing belong to a closed bill (billId);
    // newer ones form the open bill. Payments never carry a billId.
    auto assignBills = [](QList<TransactionRecord> &transactions, const AccountRecord &card) {
        QHash<QString, BillRecord> bills;
        for (TransactionRecord &t : transactions) {
            if (t.normalizedAmount >= 0 || t.date > card.closeDate) {
                continue;
            }
            int cycle = 0;
            while (t.date <= card.closeDate.addMonths(-(cycle + 1))) {
                ++cycle;
            }
            t.billId = u"%1-bill-%2"_s.arg(card.id).arg(cycle);
            BillRecord &bill = bills[t.billId];
            bill.id = t.billId;
            bill.accountId = card.id;
            bill.closingDate = card.closeDate.addMonths(-cycle);
            bill.dueDate = card.dueDate.addMonths(-cycle);
            bill.totalAmount += -t.normalizedAmount;
            bill.currency = u"BRL"_s;
        }
        QList<BillRecord> list = bills.values();
        for (BillRecord &bill : list) {
            bill.totalAmount = std::round(bill.totalAmount * 100) / 100.0;
            bill.minimumPayment = std::round(bill.totalAmount * 15) / 100.0;
        }
        return list;
    };
    const QList<BillRecord> platinumBills = assignBills(platinumTx, platinum);
    assignBills(goldTx, gold); // this one has no bill history, only billIds

    // Each closed bill paid in full from checking the day before it is due.
    // Like real Pluggy data, the bank side is a generic "Transfers" and the
    // card side "Shopping": only the matching amount tells it is a payment.
    for (const BillRecord &bill : platinumBills) {
        const QDate paymentDay = bill.dueDate.addDays(-1);
        if (paymentDay <= today) {
            checkingTx.append(tx(nextId(), u"BANK"_s, paymentDay, u"Pagamento fatura cartão"_s, u"Transfers"_s, -bill.totalAmount));
            platinumTx.append(tx(nextId(), u"CREDIT"_s, std::min(bill.dueDate, today), u"Pagamento recebido"_s, u"Shopping"_s, -bill.totalAmount));
        }
    }

    // Like Pluggy's, the card's balance is everything not paid yet: unpaid
    // bills, the open one and the installments still to come. Taken from the
    // transactions, so the limit used always covers the bills.
    double platinumDebt = 0;
    for (const TransactionRecord &t : std::as_const(platinumTx)) {
        platinumDebt -= t.normalizedAmount;
    }
    platinum.balance = std::round(platinumDebt * 100) / 100.0;
    platinum.availableCreditLimit = platinum.creditLimit - platinum.balance;
    Database::replaceAccounts(cardItem, {withRaw(platinum), withRaw(gold)});

    Database::replaceTransactions(checking.id, QDate(), withRaw(checkingTx, checking.id));
    Database::replaceTransactions(savings.id, QDate(), withRaw(savingsTx, savings.id));
    Database::replaceTransactions(platinum.id, QDate(), withRaw(platinumTx, platinum.id));
    Database::replaceTransactions(gold.id, QDate(), withRaw(goldTx, gold.id));
    // The cinema and the bookstore happen to fall about a month apart and
    // read as recurring; the demo's user said they are not (the page's "Show
    // Not Recurring").
    for (const QString &name : {u"Cinema Shopping"_s, u"Livraria Página"_s}) {
        Database::setNotRecurring(Recurring::groupKey(QString(), name, false), true);
    }
    Database::replaceBills(platinum.id, withRaw(platinumBills));

    // Investments
    QList<InvestmentRecord> investments;
    auto investment = [&](const QString &id, const QString &name, const QString &type, const QString &subtype, double balance, double profit, double rate) {
        InvestmentRecord r;
        r.id = id;
        r.itemId = bankItem;
        r.name = name;
        r.type = type;
        r.subtype = subtype;
        r.currency = u"BRL"_s;
        r.status = u"ACTIVE"_s;
        r.institution = u"Banco Exemplo"_s;
        r.balance = balance;
        r.amount = balance * 1.04;
        r.amountProfit = profit;
        r.lastTwelveMonthsRate = rate;
        r.dueDate = today.addMonths(18);
        investments.append(withRaw(r));
    };
    investment(u"demo-inv-1"_s, u"CDB Banco Exemplo 110% CDI"_s, u"FIXED_INCOME"_s, u"CDB"_s, 20450.32, 1450.32, 12.1);
    investment(u"demo-inv-2"_s, u"Tesouro IPCA+ 2035"_s, u"FIXED_INCOME"_s, u"TREASURY"_s, 12510.87, 810.87, 9.4);
    investment(u"demo-inv-3"_s, u"Fundo Imobiliário XPTO11"_s, u"MUTUAL_FUND"_s, u"REAL_ESTATE_FUND"_s, 6230.00, -120.00, 6.8);
    investment(u"demo-inv-4"_s, u"ETF Ibovespa"_s, u"ETF"_s, u"ETF"_s, 4120.45, 320.45, 14.2);
    Database::replaceInvestments(bankItem, investments);

    // Categories (Portuguese translations as Pluggy returns them).
    QList<CategoryRecord> categories;
    const QList<std::pair<QString, QString>> names = {
        {u"Groceries"_s, u"Supermercado"_s},
        {u"Food and drinks"_s, u"Alimentação"_s},
        {u"Gas stations"_s, u"Postos de gasolina"_s},
        {u"Taxi and ride-hailing"_s, u"Táxi e transporte por app"_s},
        {u"Online shopping"_s, u"Compras online"_s},
        {u"Pharmacy"_s, u"Farmácia"_s},
        {u"Entertainment"_s, u"Entretenimento"_s},
        {u"Video streaming"_s, u"Streaming de vídeo"_s},
        {u"Music streaming"_s, u"Streaming de música"_s},
        {u"Gyms and fitness centers"_s, u"Academias"_s},
        {u"Bookstore"_s, u"Livrarias"_s},
        {u"Salary"_s, u"Salário"_s},
        {u"Rent"_s, u"Aluguel"_s},
        {u"Electricity"_s, u"Energia elétrica"_s},
        {u"Internet"_s, u"Internet"_s},
        {u"Electronics"_s, u"Eletrônicos"_s},
        {u"Fixed income"_s, u"Renda fixa"_s},
        {u"Transfer - PIX"_s, u"Transferência - PIX"_s},
        {u"Credit card payment"_s, u"Pagamento de cartão"_s},
        {u"Interest"_s, u"Juros"_s},
    };
    int categoryId = 0;
    for (const auto &[en, pt] : names) {
        CategoryRecord c;
        c.id = u"%1"_s.arg(++categoryId * 1000000, 8, 10, QLatin1Char('0'));
        c.description = en;
        c.descriptionTranslated = pt;
        categories.append(withRaw(c));
    }
    Database::replaceCategories(categories);

    Database::detectInternalTransfers();

    // 90 days of balance history (demo transactions are consistent, so the
    // balances can be walked back from today).
    for (const auto &[account, transactions] : {std::pair{&checking, &checkingTx}, std::pair{&savings, &savingsTx}}) {
        QHash<QDate, double> perDay;
        for (const TransactionRecord &t : *transactions) {
            perDay[t.date] += t.normalizedAmount;
        }
        double balance = account->balance;
        QSqlQuery insert(Database::connection());
        insert.prepare(u"INSERT OR REPLACE INTO balance_snapshots (day, account_id, balance) VALUES (?, ?, ?)"_s);
        for (QDate day = today; day > today.addDays(-90); day = day.addDays(-1)) {
            insert.addBindValue(day.toString(Qt::ISODate));
            insert.addBindValue(account->id);
            insert.addBindValue(balance);
            insert.exec();
            balance -= perDay.value(day, 0.0);
        }
    }

    Database::setMeta(u"lastSyncAt"_s, now.toString(Qt::ISODateWithMs));
    return true;
}
