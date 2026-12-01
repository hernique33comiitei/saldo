// SPDX-License-Identifier: MIT
#pragma once

#include "saldocore_export.h"

#include <QString>

// Short name of a Brazilian bank from its COMPE code, the first three digits of
// an account's bankData.transferNumber ("077/0001/…" is Banco Inter). Meu
// Pluggy names every connection "MeuPluggy", but its accounts still carry the
// real bank this way. Empty for an unknown code.
SALDOCORE_EXPORT QString bankName(const QString &compeCode);
