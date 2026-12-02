// SPDX-License-Identifier: MIT
#include "pluggyexport.h"

#include "database.h"
#include "logging.h"

#include <KLocalizedString>
#include <KZip>

#include <QBuffer>
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QSaveFile>
#include <QSet>
#include <QSqlQuery>
#include <QStandardPaths>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace
{
using Row = QHash<QString, QString>;

// One table of the export: where its rows come from in the cache, the column
// that links its child tables back to it, and the cache columns that link it
// to its parent (added when the JSON itself does not carry them; Pluggy's bill
// objects, for one, have no account id).
struct Source {
    QString table;
    QString childKey;
    QList<std::pair<QString, QString>> links; // cache column → column name
    QString order;
};

const QList<Source> &sources()
{
    static const QList<Source> list = {
        {u"items"_s, u"itemId"_s, {}, u"id"_s},
        {u"accounts"_s, u"accountId"_s, {{u"item_id"_s, u"itemId"_s}}, u"item_id, type, name, id"_s},
        {u"transactions"_s, u"transactionId"_s, {{u"account_id"_s, u"accountId"_s}}, u"COALESCE(source_date, date) DESC, id"_s},
        {u"bills"_s, u"billId"_s, {{u"account_id"_s, u"accountId"_s}}, u"account_id, due_date DESC, id"_s},
        {u"investments"_s, u"investmentId"_s, {{u"item_id"_s, u"itemId"_s}}, u"item_id, name, id"_s},
        {u"categories"_s, u"categoryId"_s, {}, u"id"_s},
    };
    return list;
}

// Collects rows whose columns are only known once every row was seen: the
// leading columns first (ids, links), then every other field in name order
// (QJsonObject keeps its keys sorted, so the order Pluggy sent is gone anyway).
class TableBuilder
{
public:
    TableBuilder() = default;
    TableBuilder(const QString &name, const QStringList &leading)
        : m_name(name)
        , m_leading(leading)
    {
    }

    void add(const Row &row)
    {
        for (auto it = row.cbegin(); it != row.cend(); ++it) {
            if (!m_leading.contains(it.key())) {
                m_others.insert(it.key());
            }
        }
        m_rows.append(row);
    }

    PluggyExport::Table build() const
    {
        QStringList others(m_others.cbegin(), m_others.cend());
        others.sort();
        PluggyExport::Table table{m_name, m_leading + others, {}};
        table.rows.reserve(m_rows.size());
        for (const Row &row : m_rows) {
            QStringList cells;
            cells.reserve(table.columns.size());
            for (const QString &column : std::as_const(table.columns)) {
                cells.append(row.value(column));
            }
            table.rows.append(cells);
        }
        return table;
    }

private:
    QString m_name;
    QStringList m_leading;
    QSet<QString> m_others;
    QList<Row> m_rows;
};

QString number(double value)
{
    // Whole numbers without a decimal point, like Qt's own JSON writer; others
    // in plain notation (never 1e-05), as short as round-trips.
    if (std::isfinite(value) && value == std::trunc(value) && std::abs(value) < 9007199254740992.0) {
        return QString::number(qint64(value));
    }
    return QString::number(value, 'f', QLocale::FloatingPointShortest);
}

QString cell(const QJsonValue &value)
{
    switch (value.type()) {
    case QJsonValue::String:
        return value.toString();
    case QJsonValue::Double:
        return number(value.toDouble());
    case QJsonValue::Bool:
        return value.toBool() ? u"true"_s : u"false"_s;
    case QJsonValue::Array:
        return QString::fromUtf8(QJsonDocument(value.toArray()).toJson(QJsonDocument::Compact));
    case QJsonValue::Object:
        return QString::fromUtf8(QJsonDocument(value.toObject()).toJson(QJsonDocument::Compact));
    case QJsonValue::Null:
    case QJsonValue::Undefined:
        break;
    }
    return {};
}

bool holdsObjects(const QJsonArray &array)
{
    return std::any_of(array.begin(), array.end(), [](const QJsonValue &value) {
        return value.isObject();
    });
}

struct Children {
    QString tableName; // the parent's table, the prefix of its child tables
    QString key; // column holding the parent's id
    QString parentId;
    QMap<QString, TableBuilder> *tables = nullptr; // null: no child tables (inside one)
};

void flatten(const QJsonObject &object, const QString &prefix, Row &row, const Children &children)
{
    for (auto it = object.begin(); it != object.end(); ++it) {
        const QString path = prefix.isEmpty() ? it.key() : prefix + u'.' + it.key();
        const QJsonValue value = it.value();
        if (value.isArray() && value.toArray().isEmpty()) {
            // An empty list adds nothing: no column of "[]" next to the child
            // table that the non-empty ones of the same field fill.
            continue;
        }
        if (value.isObject()) {
            flatten(value.toObject(), path, row, children);
        } else if (value.isArray() && children.tables && holdsObjects(value.toArray())) {
            const QString name = children.tableName + u'.' + path;
            auto table = children.tables->find(name);
            if (table == children.tables->end()) {
                table = children.tables->insert(name, TableBuilder(name, {children.key}));
            }
            for (const QJsonValue &element : value.toArray()) {
                Row childRow{{children.key, children.parentId}};
                if (element.isObject()) {
                    // Lists inside a list stay JSON text: one level of tables.
                    flatten(element.toObject(), QString(), childRow, Children{});
                } else {
                    childRow.insert(u"value"_s, cell(element));
                }
                table->add(childRow);
            }
        } else {
            row.insert(path, cell(value));
        }
    }
}

QString field(const QString &value)
{
    if (!value.contains(u',') && !value.contains(u'"') && !value.contains(u'\n') && !value.contains(u'\r')) {
        return value;
    }
    QString quoted = value;
    quoted.replace(u"\""_s, u"\"\""_s);
    return u'"' + quoted + u'"';
}

QString describe(const QString &name)
{
    if (name == "items"_L1) {
        return i18nc("@info export read-me: what items.csv holds", "the connections, one per bank");
    }
    if (name == "accounts"_L1) {
        return i18nc("@info export read-me: what accounts.csv holds", "bank accounts and credit cards");
    }
    if (name == "transactions"_L1) {
        return i18nc("@info export read-me: what transactions.csv holds", "the transactions kept on this device");
    }
    if (name == "bills"_L1) {
        return i18nc("@info export read-me: what bills.csv holds", "closed credit card bills");
    }
    if (name == "investments"_L1) {
        return i18nc("@info export read-me: what investments.csv holds", "investments");
    }
    if (name == "categories"_L1) {
        return i18nc("@info export read-me: what categories.csv holds", "Pluggy's transaction categories");
    }
    const qsizetype dot = name.indexOf(u'.');
    return i18nc("@info export read-me: a child table; %1 field name, %2 parent table file", "the “%1” lists of %2", name.mid(dot + 1), name.left(dot) + u".csv"_s);
}

QString readMe(const QDateTime &when, const QList<PluggyExport::Table> &tables)
{
    QStringList lines;
    lines << i18nc("@info export read-me; %1 date, %2 time", "Pluggy data exported by Saldo on %1 at %2.",
                   when.date().toString(u"dd/MM/yyyy"_s), when.time().toString(u"HH:mm"_s))
          << QString()
          << i18nc("@info export read-me", "One file per table, with the data exactly as Pluggy sent it:");
    for (const PluggyExport::Table &table : tables) {
        lines << i18ncp("@info export read-me: file, what it holds, row count", "- %2.csv: %3 (%1 row)", "- %2.csv: %3 (%1 rows)",
                        table.rows.size(), table.name, describe(table.name));
    }
    lines << QString()
          << i18nc("@info export read-me",
                   "Columns are Pluggy's field names (%1). A field inside another one is named by its path, such as "
                   "creditData.creditLimit. A list of objects gets a table of its own, named after the list (bills.financeCharges.csv), "
                   "whose first column holds the id of the row it came from (billId). Other lists are written as JSON text.",
                   u"https://docs.pluggy.ai"_s)
          << QString()
          << i18nc("@info export read-me",
                   "Format: CSV (RFC 4180) in UTF-8, comma separated, with a dot as the decimal separator and ISO 8601 dates "
                   "(YYYY-MM-DD; times in UTC). In a spreadsheet, import it as text/CSV with comma as the separator.")
          << QString()
          << i18nc("@info export read-me",
                   "Amounts are in reais. On credit cards Pluggy sends purchases as positive amounts and payments as negative ones: "
                   "Saldo flips them on its screens.")
          << QString()
          << i18nc("@info export read-me", "These files hold account numbers, your CPF and every transaction: keep them safe.");
    return lines.join(u'\n') + u'\n';
}
}

PluggyExport::PluggyExport(QObject *parent)
    : QObject(parent)
{
}

QString PluggyExport::baseName(const QDate &day)
{
    return u"saldo-pluggy-%1"_s.arg(day.toString(Qt::ISODate));
}

QUrl PluggyExport::suggestedUrl() const
{
    QString folder = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (folder.isEmpty()) {
        folder = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    }
    return QUrl::fromLocalFile(folder + u'/' + baseName(QDate::currentDate()) + u".zip"_s);
}

QList<PluggyExport::Table> PluggyExport::tables()
{
    QList<Table> result;
    QSqlDatabase db = Database::connection();
    for (const Source &source : sources()) {
        QStringList leading{u"id"_s};
        QStringList columns{u"id"_s};
        for (const auto &[column, name] : source.links) {
            leading.append(name);
            columns.append(column);
        }
        TableBuilder table(source.table, leading);
        QMap<QString, TableBuilder> childTables;

        QSqlQuery query(db);
        if (!query.exec(u"SELECT %1, raw FROM %2 ORDER BY %3"_s.arg(columns.join(u", "_s), source.table, source.order))) {
            qCWarning(SALDO_LOG) << "Export: cannot read" << source.table;
            continue;
        }
        while (query.next()) {
            const QString id = query.value(0).toString();
            Row row{{u"id"_s, id}};
            for (qsizetype i = 0; i < source.links.size(); ++i) {
                row.insert(source.links.at(i).second, query.value(int(i) + 1).toString());
            }
            const QJsonObject object = QJsonDocument::fromJson(query.value(int(columns.size())).toString().toUtf8()).object();
            flatten(object, QString(), row, Children{source.table, source.childKey, id, &childTables});
            table.add(row);
        }
        result.append(table.build());
        for (const TableBuilder &child : std::as_const(childTables)) {
            result.append(child.build());
        }
    }
    return result;
}

QByteArray PluggyExport::csv(const Table &table)
{
    QString out;
    auto line = [&out](const QStringList &fields) {
        for (qsizetype i = 0; i < fields.size(); ++i) {
            if (i > 0) {
                out += u',';
            }
            out += field(fields.at(i));
        }
        out += u"\r\n"_s;
    };
    line(table.columns);
    for (const QStringList &row : table.rows) {
        line(row);
    }
    return QByteArray("\xEF\xBB\xBF") + out.toUtf8();
}

QByteArray PluggyExport::zip(const QDateTime &when)
{
    const QList<Table> all = tables();
    const QString folder = baseName(when.date()) + u'/';

    QBuffer buffer;
    KZip archive(&buffer);
    if (!archive.open(QIODevice::WriteOnly)) {
        return {};
    }
    for (const Table &table : all) {
        archive.writeFile(folder + table.name + u".csv"_s, csv(table));
    }
    archive.writeFile(folder + i18nc("@info file name of the export's read-me", "README.txt"), readMe(when, all).toUtf8());
    if (!archive.close()) {
        return {};
    }
    return buffer.data();
}

QString PluggyExport::save(const QUrl &target) const
{
    if (target.isEmpty()) {
        return i18n("No file was chosen.");
    }
    const QByteArray data = zip(QDateTime::currentDateTime());
    if (data.isEmpty()) {
        return i18n("The export could not be built.");
    }

    if (target.isLocalFile()) {
        QSaveFile file(target.toLocalFile());
        if (file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit()) {
            return {};
        }
        return i18nc("%1 file name, %2 system error", "Could not save %1: %2", target.fileName(), file.errorString());
    }

    // Android: a content:// URI from the system's save dialog; Qt opens it
    // through the storage access framework (a temporary file and a rename,
    // as QSaveFile does, is not possible there).
    QFile file(target.toString());
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(data) == data.size()) {
        file.close();
        return {};
    }
    return i18nc("%1 file name, %2 system error", "Could not save %1: %2", target.fileName(), file.errorString());
}
