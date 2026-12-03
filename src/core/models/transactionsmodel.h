// SPDX-License-Identifier: MIT
#pragma once

#include "rowlistmodel.h"

// Transactions, newest first, loaded page by page from the cache.
class SALDOCORE_EXPORT TransactionsModel : public RowListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString accountId READ accountId WRITE setAccountId NOTIFY accountIdChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    // "yyyy-MM" or empty for all months
    Q_PROPERTY(QString month READ month WRITE setMonth NOTIFY monthChanged)
    Q_PROPERTY(Kind kind READ kind WRITE setKind NOTIFY kindChanged)
    // Pluggy's category (its English description, the transactions' `category`),
    // or empty for all.
    Q_PROPERTY(QString category READ category WRITE setCategory NOTIFY categoryChanged)
    // One bill of the card in accountId: a bill id, "open" (the open bill, as
    // computeCardBill() counts it) or "future" (its installments to come).
    Q_PROPERTY(QString bill READ bill WRITE setBill NOTIFY billChanged)
    // When > 0, only that many rows (widget); otherwise pages of 100 + loadMore()
    Q_PROPERTY(int limit READ limit WRITE setLimit NOTIFY limitChanged)
    Q_PROPERTY(bool canLoadMore READ canLoadMore NOTIFY summaryChanged)
    Q_PROPERTY(double totalIncome READ totalIncome NOTIFY summaryChanged)
    Q_PROPERTY(double totalExpense READ totalExpense NOTIFY summaryChanged)
    // Rows matching the filters (all of them, not only the loaded pages), and
    // income minus expenses.
    Q_PROPERTY(int totalCount READ totalCount NOTIFY summaryChanged)
    Q_PROPERTY(double net READ net NOTIFY summaryChanged)
    // The categories to filter by: those of the account's transactions (all
    // accounts' without one), [{value, text, icon}] sorted by name.
    Q_PROPERTY(QVariantList categories READ categories NOTIFY summaryChanged)

public:
    enum Kind {
        All,
        Income,
        Expense,
    };
    Q_ENUM(Kind)

    explicit TransactionsModel(QObject *parent = nullptr);

    QString accountId() const;
    void setAccountId(const QString &id);
    QString searchText() const;
    void setSearchText(const QString &text);
    QString month() const;
    void setMonth(const QString &month);
    Kind kind() const;
    void setKind(Kind kind);
    QString category() const;
    void setCategory(const QString &category);
    QString bill() const;
    void setBill(const QString &bill);
    int limit() const;
    void setLimit(int limit);
    bool canLoadMore() const;
    double totalIncome() const;
    double totalExpense() const;
    int totalCount() const;
    double net() const;
    QVariantList categories() const;

    Q_INVOKABLE void loadMore();
    // 1 = transfer between my accounts, 0 = counts as income/expense,
    // -1 = back to automatic detection.
    Q_INVOKABLE void setInternal(const QString &transactionId, int value);

Q_SIGNALS:
    // One signal per filter, not a shared one: a binding that read one filter
    // was notified while reading the next, whose pending binding the read ran
    // (a page opened already filtered reported a binding loop).
    void accountIdChanged();
    void searchTextChanged();
    void monthChanged();
    void kindChanged();
    void billChanged();
    void limitChanged();
    void categoryChanged();

protected:
    QList<QVariantMap> fetchRows() override;

private:
    QList<QVariantMap> query(int limit, int offset);
    void computeTotals();

    QString m_accountId;
    QString m_searchText;
    QString m_month;
    Kind m_kind = All;
    QString m_category;
    QString m_bill;
    int m_limit = 0;
    int m_loaded = 0;
    bool m_canLoadMore = false;
    double m_totalIncome = 0;
    double m_totalExpense = 0;
    int m_totalCount = 0;
    QVariantList m_categories;
};
