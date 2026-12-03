// SPDX-License-Identifier: MIT
#pragma once

#include "saldocore_export.h"

#include <QString>

namespace Categories
{
// Breeze icon name for a Pluggy category (English description, as returned in
// the transaction "category" field).
SALDOCORE_EXPORT QString iconName(const QString &category);

// Name to show for a category: Pluggy's Portuguese translation when the UI
// language is Portuguese, the English description otherwise.
SALDOCORE_EXPORT QString displayName(const QString &description, const QString &translated);

// Key to sort names by: no accents, case folded ("Água" before "Banco").
// Not QCollator: Qt for Android has no ICU, and its POSIX collation knows
// only the C locale (code point order, "Água" after "Z") and warns.
SALDOCORE_EXPORT QString sortKey(const QString &name);

}
