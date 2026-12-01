// SPDX-License-Identifier: MIT
#include "banks.h"

#include <QHash>

using namespace Qt::StringLiterals;

QString bankName(const QString &compeCode)
{
    // Proper names: not translated.
    static const QHash<QString, QString> names{
        {u"001"_s, u"Banco do Brasil"_s},
        {u"003"_s, u"Banco da Amazônia"_s},
        {u"004"_s, u"Banco do Nordeste"_s},
        {u"021"_s, u"Banestes"_s},
        {u"033"_s, u"Santander"_s},
        {u"041"_s, u"Banrisul"_s},
        {u"047"_s, u"Banese"_s},
        {u"070"_s, u"BRB"_s},
        {u"077"_s, u"Inter"_s},
        {u"085"_s, u"Ailos"_s},
        {u"104"_s, u"Caixa"_s},
        {u"133"_s, u"Cresol"_s},
        {u"136"_s, u"Unicred"_s},
        {u"208"_s, u"BTG Pactual"_s},
        {u"212"_s, u"Banco Original"_s},
        {u"218"_s, u"BS2"_s},
        {u"237"_s, u"Bradesco"_s},
        {u"260"_s, u"Nubank"_s},
        {u"290"_s, u"PagBank"_s},
        {u"318"_s, u"BMG"_s},
        {u"323"_s, u"Mercado Pago"_s},
        {u"335"_s, u"Digio"_s},
        {u"336"_s, u"C6 Bank"_s},
        {u"341"_s, u"Itaú"_s},
        {u"348"_s, u"XP"_s},
        {u"364"_s, u"Efí"_s},
        {u"380"_s, u"PicPay"_s},
        {u"389"_s, u"Mercantil"_s},
        {u"403"_s, u"Cora"_s},
        {u"422"_s, u"Safra"_s},
        {u"623"_s, u"Banco PAN"_s},
        {u"637"_s, u"Sofisa"_s},
        {u"707"_s, u"Daycoval"_s},
        {u"735"_s, u"Neon"_s},
        {u"748"_s, u"Sicredi"_s},
        {u"756"_s, u"Sicoob"_s},
    };
    return names.value(compeCode);
}
