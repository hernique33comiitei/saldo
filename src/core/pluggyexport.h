// SPDX-License-Identifier: MIT
#pragma once

#include "saldocore_export.h"

#include <QDateTime>
#include <QObject>
#include <QQmlEngine>
#include <QStringList>
#include <QUrl>

// Everything Pluggy sent, as CSV tables in a .zip (Settings → Local data).
//
// One table per kind of object (items, accounts, transactions, bills,
// investments, categories), built from the JSON kept in the cache (`raw`):
// nested objects become columns named by their path ("creditData.creditLimit"),
// lists of objects get a table of their own ("bills.financeCharges") linked by
// the parent's id ("billId"), lists of plain values stay as JSON text. Values
// are written as Pluggy sent them: RFC 4180 (commas, CRLF, quotes doubled),
// UTF-8 with a BOM (Excel's cue for UTF-8), dot decimals and ISO dates.
class SALDOCORE_EXPORT PluggyExport : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    struct Table {
        QString name; // file name without ".csv"
        QStringList columns;
        QList<QStringList> rows;
    };

    explicit PluggyExport(QObject *parent = nullptr);

    // Where the save dialog starts: a dated file name in Downloads (Documents
    // when there is none).
    Q_INVOKABLE QUrl suggestedUrl() const;
    // Writes the .zip to `target`: a local file, or on Android the content://
    // URI the system's save dialog returns. Returns an error message, empty on
    // success.
    Q_INVOKABLE QString save(const QUrl &target) const;

    static QList<Table> tables();
    static QByteArray csv(const Table &table);
    // The .zip: a folder named baseName() holding every table and a read-me.
    static QByteArray zip(const QDateTime &when);
    static QString baseName(const QDate &day);
};
