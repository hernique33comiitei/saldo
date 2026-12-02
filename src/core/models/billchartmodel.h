// SPDX-License-Identifier: MIT
#pragma once

#include "rowlistmodel.h"

// One card's last closed bills, oldest first, then the open one: the bars of
// the card page's chart. A bar's value is in `closed` or in `open` (the other
// is 0), so the chart stacks two series to color the open bill apart.
class SALDOCORE_EXPORT BillChartModel : public RowListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString accountId READ accountId WRITE setAccountId NOTIFY accountIdChanged)
    Q_PROPERTY(int months READ months WRITE setMonths NOTIFY accountIdChanged)
    Q_PROPERTY(double maxValue READ maxValue NOTIFY summaryChanged)
    // Closed bills in the chart (the open one is not counted).
    Q_PROPERTY(int closedCount READ closedCount NOTIFY summaryChanged)

public:
    explicit BillChartModel(QObject *parent = nullptr);

    QString accountId() const;
    void setAccountId(const QString &id);
    int months() const;
    void setMonths(int months);
    double maxValue() const;
    int closedCount() const;

Q_SIGNALS:
    void accountIdChanged();

protected:
    QList<QVariantMap> fetchRows() override;

private:
    QString m_accountId;
    int m_months = 6;
    double m_maxValue = 0;
    int m_closedCount = 0;
};
