# Saldo — project guide

Kirigami app (QML + C++20/Qt6, CMake+ECM) and Plasma 6 widget that show personal finances from
**Open Finance Brasil** through the **Meu Pluggy personal-use API**: bank balances, credit card
limits, bills, investments and transactions. Brazilian banks only. Desktop (KDE Plasma) first; the
app (not the widget) also targets Android.

- Repo: [https://github.com/hernique33comiitei/saldo](https://github.com/hernique33comiitei/saldo) (push over SSH, personal account only)
- App-id: `io.github.hernique33comiitei.Saldo` · binary / icon / gettext-domain: `saldo`
- Plasma widget id: `io.github.hernique33comiitei.saldo` · QML modules: `org.saldo` (app), `org.saldo.core` (shared core)

## Conventions (must follow)

- **Code, comments, CLAUDE.md, the release skill and commit messages are English only.** The UI
  is localized via KI18n: source strings in English, Portuguese **only** in `po/pt_BR.po`
  (compiled to `saldo.mo` by CMake). The exception is what faces users on GitHub: `README.md`,
  `SECURITY.md`, the issue forms (`.github/ISSUE_TEMPLATE/`), the repository description and the
  README screenshots are in **Brazilian Portuguese**, because the app only works with Brazilian
  banks (Open Finance Brasil), so that is its audience.
  Changelogs (spec, debian, metainfo, release notes) stay English.
  - App QML (`src/app/`) uses `i18n()`. QML that also runs inside plasmashell (`src/core/qml/`,
    `plasmoid/`) uses `i18nd("saldo", …)`, because plasmashell has another default domain.
  - C++ in `src/core/` builds with `TRANSLATION_DOMAIN="saldo"` for the same reason.
  - The app language can be overridden in Settings (`Config.language`: "", "en", "pt_BR").
    `main.cpp` applies it with `KLocalizedString::setLanguages` before the first `i18n()` (it
    spots `--demo` first, so the demo reads its own config), and `useFrameworkCatalogs()`
    (`frameworkcatalogs.cpp`) swaps the Qt catalogs KDE Frameworks and Qt load for the *system*
    language (Kirigami's “Search…”/“Open drawer”, the style's menus) for the app's, including
    those of libraries QML loads later. Dialog buttons get our own `i18n` texts
    (`standardButton(…).text` in `onAboutToShow`): Qt's come from the platform in the system
    language. The widget always follows the system language: `setLanguages` inside plasmashell
    would change every applet.
- Git pushes go over SSH with the personal key. Author: Henrique Oliveira
  <henriik.dev@gmail.com> (already set in this repo's `git config`).
- **No Claude attribution** in commits or PRs (no `Co-Authored-By`, no "Generated with…").
- **The app installs nothing.** Its only external tool is `secret-tool` (libsecret), a warn-only
  check (`Credentials.keyringAvailable` → banner). Runtime QML modules are declared in packaging;
  `install.sh` installs the dev dependencies.
- **Secrets only in the keyring**: Client ID + Secret via `secret-tool` on desktop, QtKeychain
  (Android Keystore) on Android. The Pluggy API key lives in memory only. Never write any of
  them to files, settings or logs.
- **No daemon, no D-Bus.** Pluggy data changes once a day, so the app and the widget each run
  the core in-process and poll on a timer; a lock file serializes syncs and a stamp file tells
  the other process to reload. Only add a daemon if a feature truly needs persistent background
  work.
- **Paths always through `Paths::`** (explicit files shared by the app and plasmashell). Never
  `AppDataLocation`/`AppConfigLocation` on desktop: inside the widget they would point at
  plasmashell's directories.
- **Optional SQL filters:** a null `QString` binds as SQL `NULL`, and `NULL = ''` is never true,
  so `WHERE (? = '' OR col = ?)` returns nothing when the filter is unset (the old raw data page came
  out empty that way). Write `COALESCE(?, '') = ''`.
- **A subquery behind a condition** goes in a `CASE WHEN <cheap condition> THEN (SELECT …) ELSE
  0 END`, never `<condition> AND (SELECT …)` inside an expression (a value: `NOT COALESCE(…)`, a
  `SELECT` column): SQLite before 3.51 (the APK's 3.50, Debian 13's 3.46) evaluates both sides
  there, so a correlated subquery ran for every row of the period, and the overview's cash flow
  took 14 s on a phone (#30; `futureInstallmentValueSql()` in `cardbills.cpp`). Index what the
  subquery looks up (`transactions_purchase`).
- **Numbers, dates and names:** numbers (money in any currency, `Money.percent`,
  `Money.number`; never `toLocaleString(Qt.locale())` in QML) and numeric dates are always
  Brazilian (`dd/MM/yyyy`, like the money), and month/day names and Pluggy's category names
  follow the app's language (`MoneyFormat::uiLocale()`, from `KLocalizedString::languages()`).
  Never `QLocale::system()`: a phone set to English (US) showed `11/30/26`, "November de 2026"
  and English categories with the app in Portuguese.
- **Money sign:** negative = money going out, everywhere. Only `PluggyParser::normalizedAmount`
  knows that Pluggy reports card movements with the opposite sign; never flip amounts elsewhere.
- **Internal movements** (money moving between the user's own accounts) are neither income nor
  expense. `Database::detectInternalTransfers()` sets `transactions.internal` after every sync:
  Pluggy's "Same person transfer"/"Credit card payment" categories, PIX/TED to the user's own
  CPF/CNPJ (`counterparty_document` ∈ accounts' `tax_number`), equal out/in pairs between
  connected bank accounts within 3 days (transfer categories on both sides, so coincidences
  like a taxi and its reimbursement stay counted), and bank → card bill payments within
  −2…+7 days (the card side often says "Shopping"). Pairs are matched closest first (walking
  outflows by date paired a card payment with a transfer six days earlier); ties still match. Manual overrides (`transaction_overrides`,
  set from the transaction dialog) win. Every aggregate uses `Database::countedSql()`,
  `incomeSql()` and `expenseSql()` (aliases `t`/`a`): income only from bank accounts, money into
  a card that isn't a payment is a refund and lowers expenses. Verified against real data: without
  these rules income and expenses came out inflated by the internal movements.
- **Recurring charges** (Planning → Recurring: `recurring.cpp`, `RecurringModel`,
  `pages/RecurringPage.qml`; on the desktop Planning is an `expandible` sidebar action whose
  pages are its children, restyled by `UI.SidebarChrome`: the title as the phone drawer's caption,
  in line with the rows' content (Kirigami draws it like a page, with the icon and a larger
  heading, and it read as one), and the pages as rows like any other (not indented)): found in the counted transactions of the last 400 days (an annual
  charge needs a year and a bit), installments and money into a card left out, grouped by the
  counterparty's CPF/CNPJ or else the description without accents, digits or punctuation, and by
  direction. The rhythm comes from the mean gap (weekly 5.5–8.5 days … annual 345–385) with a
  minimum of charges; confidence = 0.65 × date regularity + 0.35 × amount regularity, at least
  0.40. Date regularity is measured against a fifth of the gap: with the coefficient of
  variation, purchases on any day of each month (a bookstore, a cinema) scored 0.7 and came out
  monthly. A salary in two parts splits by day of month into two monthly ones (keys `#1`/`#2`,
  the earlier usual day first); the next date keeps the usual day, counted from the month the
  last charge was due in (a charge of the 31st paid on the 1st was late). A price increase is
  two equal charges and then a higher one, shown while the new price has come at most twice.
  "Not recurring" is user data (`recurring_overrides`, by key), and so is the "Active" switch
  (`recurring_choices`: the choice and the last charge it was made on), which overrides the dates
  until a newer charge comes (switched off, one charged again is back by itself); choosing what
  the dates say clears it, or one switched on by hand would never stop. `Recurring::applyChoices()`
  is the one place that applies it (the forecast must use it too). The demo's cinema and bookstore
  happen to fall about a month apart, so the demo marks them not recurring.
- **Card bill ≠ limit used.** A card account's `balance` is the whole debt (future installments
  included) and its `creditData` close/due dates are those of the **last closed** bill. The open
  bill is not a `/bills` object yet: it is the card transactions with no `billId` (all PENDING),
  but only the **next installment of each purchase** (same `purchase_date` + total): some cards
  list every installment still to come without a `billId`, all dated on the purchase day
  (`futureInstallments`; verified 2026-12-01: they inflated "Next bills" by R$ 1.3k). The parser
  dates such an installment N N−1 months after the purchase (`source_date` keeps Pluggy's date,
  which the sync window goes by), and the month list stops at the current month (the overview
  opened on a month ahead). `computeCardBill()` (`cardbills.cpp`) is the only
  place that knows this: open bill, last closed bill, what is still to pay on it while not due
  (money into the card since it closed), and "Next bill(s)" = open + closed-not-due, summed by
  `FinanceSummary.nextBills`. An overdue bill with no payment found is flagged, never added to
  "Next bills" (Pluggy may not list the payment). Verified against real data: the open bills
  summed to about half of the limit used. The same rule lists a bill's rows:
  `openBillFilter()`/`futureInstallmentsFilter()` feed `TransactionsModel.bill` ("open", "future"
  or a bill id: `t.bill_id`, whose non-internal rows add up to the bill's total in real data), and
  `futureInstallmentsByBill()` puts installment N of a purchase whose installment K is open on the
  bill N − K months after the open one. The statement (any account, any month, the widget's list)
  and every month total (`CashflowModel`, `CategorySpendModel`, `FinanceSummary`'s month) leave
  future installments out (`NOT allFutureInstallmentsFilter()`): dated months ahead, they sat at
  the top of "All months", and one dated later this month made the overview's month R$ 549,90
  more than the statement's; they show only under their card.
- **Card page:** `BillChartModel` (the last 6 closed bills, oldest first, then the open one; each
  bar in `closed` or `open`, stacked, so the open one gets its own color) drawn by `BillsChart`;
  a bar or a bill row opens that bill's transactions. Phones: 4 closed + the open one, bars at
  `barShare` 0.65 of their column (BarChart centers each bar in its column; fewer bars would grow
  wide), and the chart is only a picture (`interactive` false; a tooltip under the finger covered
  the card, and picking a bar to compare repeated the list under it): the newest bar solid among
  muted ones (`emphasizeLast`, bar colors passed in from `UI.Tokens`), its bill named above the
  chart (`BillRow` `headline`) as the way into it. Bill rows (`components/BillRow.qml`): month +
  amount, then due date + a colored "+12%" (`Money.signedPercent`; red = grew). "vs. previous" compares closed bills only (the
  open one grows until it closes). Bill page titles come from `MoneyFormat::billTitle()` (month
  name inside a sentence: lowercase in Portuguese). `--page card` opens the first card (tests,
  screenshots; not in `--help`).
- **Balance history comes from daily snapshots** (`balance_snapshots`, written by every sync).
  Never rebuild it from transactions: some banks move money (automatic savings) without
  transactions and the rebuilt history went below zero. `transaction_overrides` and
  `balance_snapshots` are user data: kept when the cache schema changes or is cleared.
- **Charts and model totals:** `RowListModel` emits `summaryChanged` (the NOTIFY of every total
  such as `maxValue`) *before* swapping rows. KQuickCharts keeps the range it had when data
  arrived, so the old order drew every bar at full height. Charts set an explicit round range
  from `chartscale.js` (value axis labels and grid lines must match the bars/line); that is safe
  only because of that signal order. Axis labels use `Money.axisLabel(value, step)` (unit and
  decimals follow the step). KQuickCharts' `AxisLabels` spreads labels edge to edge, so month
  labels under bars are a `Row` of equal-width centered labels instead. X labels always sit
  centered under their data, never glued to the corners, while the data still spans the whole
  width: in the balance chart the first/last days sit half a date label (plus `largeSpacing`)
  from the edges and the line continues flat from there to the edges. The continuation's line is
  antialiased (same sub-pixel height as `LineChart`), its fill is not, and x positions are whole
  pixels; otherwise a step or a darker column shows at the junction. The value axis is as wide as
  a `TextMetrics` of its widest label whose font comes from a hidden `QQC2.Label`: with
  `Kirigami.Theme.smallFont` on the `TextMetrics` itself (not an item) it measured narrower than
  the labels on Android (they spilled into the card's padding) and wider on the desktop (indented).
- **Color theme** (Settings → Appearance → Theme, `Config.theme`: "", "light", "dark";
  `src/app/colorscheme.cpp`, every platform, the app only; `--theme` overrides it for one run):
  Light/Dark activate Breeze Light/Dark with `KColorSchemeManager` (the KColorScheme library
  carries both schemes, so no Plasma files are needed), and Kirigami's theme follows the active
  scheme, icons included. "" (System) is: on Plasma (`XDG_CURRENT_DESKTOP` has KDE), Plasma's own
  scheme, untouched and followed live by KDE's platform theme, so `KColorSchemeManager` is not
  even created then (when created outside KDE's platform theme it picks a Breeze scheme by
  itself); elsewhere (GNOME, Android) Breeze Light or Dark from `QStyleHints::colorScheme`.
  Off Plasma the choice also goes to `QStyleHints::setColorScheme` (Android's bar icons, window
  decorations), but Light/Dark never depend on it: not every platform theme honors the request.
  The widget follows Plasma. Check with `--demo --theme …` and `XDG_CURRENT_DESKTOP=KDE` (with a
  `kdeglobals`) or `GNOME` (without), and on the phone with `tools/phone-test.sh matrix`.
- **Overview month:** the select at the top of the overview (the month chips on phones) drives
  everything there that depends on a month: `CategorySpendModel.month` and `CashflowModel.endMonth`
  (the chart's last pair of bars, the "in the month" totals and `MonthInsights`: the share of the
  income kept, `endSavingsRate`, and in the current month from its 7th day the expenses by its
  end at the pace so far, `endPaceProjection`, counting only what is dated up to today). Stat
  cards, limit, balance history and what is left after the next bills
  (`FinanceSummary.afterNextBills`) are not per month. Both keep the picked month when a sync
  rebuilds the list. Each category carries its change against the month before
  (`CategorySpendModel` `change`, red when it grew, `ChangeLabel`); the current month is compared
  with the month before *up to the same day* (against the whole month, every category read
  "−70%" early in the month). A category (all expenses for "Other") or a cash-flow bar (mouse
  only) opens that month's statement through `Main.openStatement()`: beside the overview on the
  desktop (`DynamicColumns` only while it is open and the window has 45 grid units; another
  click replaces it, Close pops it), over it on phones. A page opened already filtered needs one
  NOTIFY signal per filter in its model: with a shared one, a binding that read one filter was
  notified while reading the next, whose pending binding the read ran (a binding loop warning).
- **Cache schema changes:** bump `SchemaVersion` *and* list the new column in `SentinelColumns`
  (`database.cpp`). A new user-data table (never in `Tables`, like `recurring_overrides`) needs
  no bump: `CREATE TABLE IF NOT EXISTS` runs on every start and a rebuild never drops it. `ensureSchema()` runs under `BEGIN IMMEDIATE` and rebuilds the cache when the
  version differs or a sentinel column is missing; a DB with a newer version is never touched.
  Why: on the 2026-11-22 upgrade an old plasmashell recreated v1 tables while the app stamped
  version 2, every transaction insert failed, and the app showed zero income/expenses. Failed
  cache writes now surface as sync errors. After installing a schema change, restart plasmashell
  (`./install.sh --restart-plasma`). Every connection keeps SQLite's temporary files in memory
  (`temp_store=MEMORY`): Qt's SQLite looks for `/var/tmp`, `/usr/tmp`, `/tmp`, which an Android
  app cannot write, and dropping a large table in the rebuild's transaction spilled its statement
  journal there and failed with "disk I/O error" on every start (#19).
- **One Meu Pluggy item per bank.** The authorization page ("Selecione a conta") shares a single
  bank, so each bank is its own item (max 5), and Pluggy names every one "MeuPluggy". Always show
  a connection through `Config::displayItemName()` (user-given name → connector name → the bank
  from its accounts' `bankData.transferNumber` COMPE code, "Inter · <id start>" (`bankName()`,
  `Database::itemInstitution()`) → "Meu Pluggy · <id start>"), never the raw `connector_name`.
- **Pluggy dashboard labels** (Portuguese UI) are quoted verbatim inside English strings, e.g.
  `“Itens Conectados”`, with an `i18nc` context telling translators to keep them as is.
  Keep the setup guide (`SetupPage.qml`) in sync with the dashboard if Pluggy renames things.
- **UI vocabulary**: Kirigami pages/actions/FormLayout, colors from `Kirigami.Theme`, sizes from
  `Kirigami.Units`, Breeze icon names (prefer `-symbolic` in lists; no bundled images besides
  the app icon). Widget-only controls come from `org.kde.plasma.components`. The one exception
  to theme colors is the phone overview's `BalanceHero`: the app icon's green (`UI.Tokens.brandStart`/
  `brandEnd`), darkened so its white text keeps a 4.5:1 contrast (the icon's own `#1b9e6b` gave 3.4:1).
- **Theme colors never go into a model** (a `Repeater` of `{name, color: Kirigami.Theme.…}`): when
  the colors change (a page disabled during a page transition switches color group), the Repeater
  rebuilds its items while Kirigami is still handing the new colors to them, and the app crashes
  (SIGSEGV in `PlatformThemeData::setColor`). Put the color's name in the model and look it up in
  the delegate (`Kirigami.Theme[modelData.colorRole]`), or use fixed items. Met twice: the bills
  chart's legend on the desktop, and on the phone cards → card → a bill's transactions → another
  tab, every time (the transactions page's Income/Expenses tiles).
- **Cards:** use `UI.Card`/`StatCard` (see Design system; `UI.Card` is borderless and tonal on phones). `Kirigami.AbstractCard` stretches its `contentItem` to
  the whole card minus padding (the header is not subtracted), so a layout used directly as
  `contentItem` spreads its nested layouts and pushes the last rows past the card's edge.
  `UI.Card` keeps its column at its own height inside a wrapper `Item`; do the same for any
  other `AbstractCard`. Detail and settings pages use cards with "label … value" rows, not a
  centered `FormLayout` next to full-width content. Settings: two columns of `UI.Card`s on
  wide windows (one on narrow ones), a `SettingRow` per option (name + description left,
  control right), field labels above the fields.
- **Spacing:** page margins (Kirigami's default `Page` padding), card padding and gaps between
  cards are all `Kirigami.Units.gridUnit`; rows inside a card `largeSpacing`; a label and its
  value `smallSpacing`. On phones a card's title gets `largeSpacing` more under it (`UI.Card`'s
  `headerGap`): with the rows' own gap only, the title did not stand apart from the first row. `AbstractCard`'s own default padding (`largeSpacing`) is too tight, so
  `UI.Card`/`StatCard` set `gridUnit`. A card's header height comes from its title only
  (header buttons overhang it), so titles of cards side by side line up.
- **Narrow windows** (the window minimum is 20 grid units, ~360 px; Android is narrow too): in Qt
  layouts an item with `Layout.fillWidth: false` (buttons, amounts, a donut) keeps its implicit
  width, so a row of them that does not fit pushes the card, and everything in it, past the
  window's edge. Rows like that go side by side only when they fit and stack otherwise, decided
  from the card's/page's width (never from the content's own implicit width, which would feed
  back), or use a `Flow`; labels take `fillWidth` and wrap or elide; long IDs use
  `Text.WrapAnywhere`; no fixed `Layout.minimumWidth` on fields. Check every page at 365 px.
  Text followed by something that must stay right after it (a description and its installment
  badge): the label gets `fillWidth`, `preferredWidth: 0`, `maximumWidth:
  Math.ceil(implicitWidth)` and `horizontalStretchFactor: 1000`, then the badge, then a filler
  `Item` (stretch 1). Layouts round widths down: at its plain `implicitWidth` the label came out a
  fraction of a pixel short and elided with room to spare; a label without `fillWidth` never
  shrank and pushed the row past the window; preferred 0 keeps a long text from widening the page.
- **Phones** (`Kirigami.Settings.isMobile`: Android; the desktop never changes with these): the
  five sections are tabs at the bottom (`UI.TabBar` in `Main.qml`, labels of about 8
  characters, `@title:tab` contexts: "Resumo", "Extrato", "Investir"), and the drawer keeps
  the Planning pages (Recurring), the setup guide, Settings and About; the overview links to
  Recurring (no tab is left for it). The tab bar is the window's footer on phones only: on the
  desktop there is no footer at all, because Kirigami shortens the sidebar drawer by the footer's
  height even when the footer is hidden (it ended 120 px above the bottom). Page actions stay in the header
  (`pageStack.globalToolBar.style: ToolBar`; Kirigami's mobile default stacks a toolbar of
  their own on the tabs), icon-only there (`displayHint: IconOnly`). The five main pages are `RefreshablePage` (pull-to-refresh runs
  `SyncManager.sync()`), made on the first visit and kept, on every platform (`showPage()`,
  `pageCache`): made again on every visit, going back to the overview took about 2 s on a phone
  (#30). Kirigami destroys only the pages it made, so they go back to a hidden shelf; a kept
  page's header `Loader` is emptied before it goes back in the row, or it is loaded while
  Kirigami has set its page row to null ("Unable to assign [undefined] to bool"). No keyboard shortcuts on phones (`shortcut: Kirigami.Settings.isMobile
  ? "" : …`): the header's overflow menu drew "Ctrl+H" over the item's text. Check phones with `QT_QUICK_CONTROLS_MOBILE=1
  QT_QUICK_CONTROLS_STYLE=org.kde.breeze QT_QPA_PLATFORMTHEME=none` at 360 px, then on the phone (adb).
  - **Phone look** (current Android apps): one surface color everywhere, Kirigami's View colors
    (every page sets them on phones, and the header, `UI.TabBar` and the drawer use them too:
    list pages took View and the others Window, two greys side by side). The header is flat (no
    separator, a bit taller) and pages use `UI.PageTitle` (large, bold) as their `titleDelegate`.
    `UI.TabBar` replaces `Kirigami.NavigationTabBar` (a framed button for the current tab) with
    a pill behind the icon, and pads itself by `SafeArea` like Kirigami's own bars. The drawer is
    wider and rounded, with `PhoneDrawerContent` (app, last update, what is connected, then
    `UI.DrawerItem` pills) instead of Kirigami's action list. Cards are `UI.Card` (borderless, tonal
    on phones), icons in rows and tiles sit in a `UI.IconBadge`, filters are `UI.Chip`s, list
    sections use `UI.SectionHeader`, and the setup guide's steps (`SetupStep`, a template `T.Control` so the
    desktop keeps the bare rail) become cards, the open one tinted. The overview is its own page (`PhoneOverviewPage`, picked in
    `showPage()`); the list pages (transactions, accounts, cards, investments) stay one page with
    phone delegates/headers inside, since some are also pushed (an account's transactions).
  - **The desktop must stay pixel-identical**: phone-only values go in `Component.onCompleted`
    under `isMobile` (paddings, the drawer's width and background, the header's colors), never as
    `phone ? x : undefined` bindings — `undefined` resets to Qt's base value, not the KDE style's
    (rows and headers grew on the desktop that way). Compare desktop screenshots of every page
    before and after (`magick compare -metric AE` must print 0).
- **About page** is ours (`pages/AboutPage.qml`), not `Kirigami.AboutPage`: that one always draws
  initials avatars for authors and opens the license in a sheet glued to the top. Ours has no
  avatars and no "Libraries in use" card, and shows the license in a `UI.Sheet`, centered on the desktop
  (`maximumWidth` set, or the unwrapped text stretches it to the window), a bottom sheet on phones.
- **Hiding values:** every page with amounts has the eye in its header (`PrivacyAction`, Ctrl+H on
  the desktop, after Refresh). Each page has its own copy: Qt hands a shortcut shared by several
  actions to one of them per press, and they all toggle `Config.privacyMode`. Amounts go through
  `MoneyLabel` or `Config.privacyMode ? Money.masked : Money.format(…)`.
- **Widget status:** `Plasmoid.status` is `NeedsAttentionStatus` only for what the user must fix
  (`FinanceSummary.actionNeeded`: a connection to reconnect, an expired authorization;
  `SyncManager.actionNeeded`: rejected credentials, an item not found, the local cache), because
  Plasma's tray pulses such an item without end: on 2026-11-28 Pluggy answered 502/504 all day and
  the item blinked in the tray. Passing errors (`PluggyClient::Reply::needsUser()` false: no
  network, HTTP 429, 5xx) and notices (authorization expiring in ≤ 30 days, data not updated) only
  show the red dot and the tooltip.
- Card rows (list, widget) show only the card and its limit; bills live on the detail page and
  in the overview's "Next bills".

## Design system (`org.saldo.ui`)

The UI is built from our own design system, organized like a web `@company/ui` package:
`src/app/ui/` is the static QML module `org.saldo.ui` (linked into the app, `Q_IMPORT_QML_PLUGIN`
in `main.cpp`), imported as `import org.saldo.ui as UI`. Every page and app component is built
from it (enforced, see Rule).

- **Tokens** (`UI.Tokens`, singleton): every radius, tint amount, type scale step, size and the
  brand greens, by role (`radiusCard`, `tintSurface`, `tintField`, `fontMoneyLarge`,
  `chipHeight`…), plus `UI.Tokens.tint(background, color, amount)`. Spacing stays `Kirigami.Units`,
  colors come from `Kirigami.Theme` tinted by token amounts. No literal tints, radii or hex colors
  outside the module.
- **`UI.Platform`**: `isPhone`, the one place that decides phone vs. desktop, and
  `keyboardTop(window)`, where the on-screen keyboard starts (Qt reports it in physical pixels on
  Android, scaled by the ratio of its width to the window's).
- **Components are adaptive**: one component per control, based on the KDE control itself
  (`UI.TextField` is a `QQC2.TextField`, `UI.Sheet` a `Kirigami.Dialog`…). On the desktop it is
  that control untouched, so the desktop stays pixel-identical; on phones it gets the design
  system's look in `Component.onCompleted` (never `phone ? x : undefined` bindings, see Phones).
  - Layout: `Card` (a `Kirigami.AbstractCard`; no title → no header), `SummaryHeader`,
    `SectionHeader` (a `ListSectionHeader`; the `section.delegate` of lists), `ListRow` (an
    `ItemDelegate`; `variant` List: a list's delegate, on phones with the page's side margins;
    InCard: a row among a card's content, text in line with the card's title and only the pressed
    tint reaching into the card's padding; on phones 1.5 × `largeSpacing` at the sides and
    `largeSpacing` above and below the text, the style's background insets cleared (see Phone
    gotchas); rows one after another sit in a `ColumnLayout` with no spacing, their padding
    keeping them apart (with the card's spacing too, the overview's categories came out loose); pages
    set no paddings, insets or margins of their own on rows), `PageTitle`, `IconBadge`, `Badge` (a few characters in a tinted
    pill after a row's text: an installment "3/10"; `TransactionContent`, in the core, takes it
    as `installmentBadge`, and the widget passes its own in Plasma's look), `StatTag` (a total in a
    tinted pill, label + value in the tint's color: the statement's totals under its filters, in
    a `Flow`), `Chip` (`dropDown`
    opens a menu; `removable`: a filter that is on, named by the chip, whose ✕ emits `removed()`),
    `TabBar`, `DrawerItem`, `FormLayout`, `InfoRow` ("label … value", the value right-aligned and
    wrapped when too long beside the label: the phones' detail sheets, where a centered
    `FormLayout` put the labels right-aligned beside full-width content).
  - Controls: `Button` (`variant`: Secondary/Primary/Flat), `IconButton`, `TextField` (`error`),
    `PasswordField`, `SearchField`, `TextArea`, `Select`, `NumberField`, `Switch`, `Menu`,
    `BusyIndicator`. Feedback: `Banner`, `EmptyState`, `Toast`, `Callout` (a reading of the numbers
    beside it, not a message about the app: an icon, a bold line and a sentence on a tonal panel; the
    overview's credit limit). Overlays: `Sheet`, `ConfirmSheet`.
  - `Toast`: one per window (`Main.qml`), pages call `applicationWindow().toast.show(text,
    UI.Toast.Positive|Error|Information)` (good news 4 s, the others 10 s; one at a time). Desktop:
    Kirigami's passive notification, but closed by the toast's own timer: Kirigami's only runs
    while the pointer is not over it, and after the export's save dialog it stayed up until
    clicked. Phones: above the tabs, in the inverse of the page's colors, tap to close.
  - Shared phone parts: `FieldBackground` (filled + hairline: a fill alone vanished on cards),
    `PillBackground`/`PillContent` (buttons), `RoundButtonBackground` (icon buttons),
    `SheetBackground` + `SheetStyle` (bottom sheets).
- **Phone gotchas met** (each fixed in the component, keep them):
  - A KDE style sets some paddings side by side (`leftPadding`…), which win over `padding`: set
    each side (TextArea, PasswordField).
  - The style also insets a control's background inside it (an `ItemDelegate`'s by 4 px on each
    side), so a background of our own ends short of what the padding says: with an 8 px padding,
    `ListRow`'s pressed tint sat 4 px from the text and still looked cramped. Clear the insets
    where the background must reach the padding's edge (`ListRow` InCard). A screenshot does not
    tell padding from inset: log the real values on the phone (`console.warn`, `phone-test.sh log`).
  - Visual objects created on a Popup (not an item) warn "not placed in the graphics scene":
    create them on an item (`popup.contentItem.parent`, `drawer.contentItem`).
  - Bottom sheets (`SheetStyle`, for `Sheet`, `ConfirmSheet`): Breeze's gridUnit dialog margin
    made Qt shrink a sheet at the bottom edge and cut its content (margins cleared, top margin kept
    for the status bar); a dialog's footer sits outside its padding, so the gesture bar's room goes
    into it, or into the sheet when the footer has no buttons (Kirigami's `bufferMode` strip
    ignores padding); while the keyboard shows, sheets sit on it with a gridUnit gap; drag down on
    a strip over the top to close (the handler resets its translation before reporting the
    release, so the distance is kept while dragging); the enter transition leaves a fixed `y`,
    bound again on `opened` (a `Connections`: the popup's `opened` property hides the signal).
    Kirigami's own footer buttons get the pill look (accept Primary, reject Flat, text only) and
    its close button the round one.
    Kirigami's ScrollView turns off the horizontal bar but not the flicking and sizes the content
    by its implicit width, so a dialog's desktop measures (`preferredWidth` 24 grid units, texts
    of 22) made the transaction sheet scroll sideways on a 360 dp phone: the content is as wide
    as the sheet and flicks vertically only. `Sheet` pads its content by gridUnit on each side
    whatever padding the dialog sets for the desktop (largeSpacing put the switches closer to the
    edge than the title). Text in a sheet is not selectable on phones: a touch on the license
    (`SelectableLabel`) started a selection whose handles and Copy menu stayed on the screen
    while the text scrolled.
  - `Select` keeps the ComboBox's delegate (replacing it reset the current index to -1) and sets
    its sheet's close policy after installing it (the ComboBox gives a new popup "close on a press
    outside its parent", and the parent is the whole window).
  - `NumberField` keeps the style's step indicators (the SpinBox hit-tests them) see-through under
    its round − / + (replacing them left the old ones computing on a null parent), and asks for a
    width that leaves the value room.
  - `Banner` keeps its icon centered on wrapped text (Kirigami pins it to the top).
  - `Switch` wraps its text (the style's label keeps one line); give it `Layout.fillWidth`. At its
    one-line width, "Contar este cartão no limite geral" widened the card page's first card past
    a 360 dp screen.
  - `Menu` keeps the safe area's margins (the window is drawn behind the system bars): the
    statement's long category menu ended under the navigation buttons.
  - `BillsChart`'s hover `MouseArea` keeps `hoverEnabled` off on phones: with it, a finger
    that scrolled the page onto the chart left the tooltip up after it lifted.
  - Buttons Kirigami draws itself (page headers' actions, back and overflow, the drawer's ☰) get
    the round pressed state from `UI.PhoneChrome` (in `Main.qml`), again after every page change:
    headers are built per page, their buttons late.
  - `PageTitle` takes the header row's width minus the other items, the actions counted at their
    implicit width: Kirigami's `ActionToolBar` asks for a preferred width of 0 (minimum: the ⋮
    button), so a long title ("Mastercard Platinum") took the room and sent the card page's two
    icons to the overflow menu.
- **App compositions** that know the data (`BalanceHero`, `StatCard`, `PhoneDrawerContent`,
  `PhoneCardRow`, `BillRow`, `MonthInsights`, `ChangeLabel`, `PrivacyAction`, `SetupStep`, `NoDataMessage`, `SyncStatusLabel`) stay in `src/app/components/`,
  built from `UI.*`: the design system never imports the app's data.
- **Catalog** (the Storybook): `pages/GalleryPage.qml`, `saldo --demo --page gallery` (phone:
  `tools/phone-test.sh run --demo --page gallery`). Every component in its states; the
  interactive ones (sheets, select) come first, so adb can tap them without scrolling. A new
  component goes there first. Its texts are samples, not translated.
- **Rule:** pages and app components use `UI.*`, never create the controls the design system
  wraps (`QQC2.Button/TextField/ComboBox/Switch/SpinBox/ToolButton/ItemDelegate/Menu…`,
  `Kirigami.Dialog/PromptDialog/InlineMessage/PlaceholderMessage/AbstractCard/ListSectionHeader/
  FormLayout…`), nor call `showPassiveNotification`, nor use literal looks. `tools/check-ui.sh` lists what bypasses it; the ctest
  `check-ui` runs it `--strict`, so the tests fail.
- **Checking a change:** desktop screenshots of every page (light/dark, wide/narrow) against the
  previous commit built in a worktree, taken the same day (the demo data is dated from today: a
  baseline from yesterday differs everywhere), must be identical (`magick compare -metric AE` =
  0); phone screenshots of the touched pages and of the gallery, in the desktop's phone mode first,
  then on the phone (adb). In adb taps, scale coordinates by the shot's real size (720 px wide).

## Commits

- **Format:** `<type>: <summary>` — type lowercase, summary in the imperative mood
  ("add", "fix", "drop", not "added"/"fixes"), English, concise (aim ≤ 72 chars),
  no trailing period.
- **Types used here:** `feat` (user-facing feature), `fix` (bug fix), `ui`
  (QML/layout/visual), `widget` (Plasma widget), `docs`, `i18n` (translations), `test`,
  `ci` (workflows), `packaging` (spec / debian / metainfo / desktop / android), `refactor`,
  `chore` (cleanup, deps, misc).
- **Body (optional):** after a blank line, explain the *why* for anything non-obvious.
  Wrap at ~72 cols.
- **Never** add Claude attribution (`Co-Authored-By`, "Generated with…") — see above.
- One logical change per commit; don't mix unrelated areas.

Examples:

```
feat: show the minimum payment on the card detail page
widget: hide the balance label inside the system tray
i18n: translate the new sync error messages
```

## Issues

- **Future work lives in GitHub issues of this repo**: one issue per task with its implementation
  plan, grouped in milestones, and a roadmap issue with the order. Take the next task from the
  roadmap; new ideas and bugs found on the way become issues of their own (and a line in the
  roadmap), not notes left in a chat or a file.
- **One roadmap at a time, always pinned.** The open `[ROADMAP] - …` issue (now #17) is pinned
  (`gh issue pin N`) as soon as it is created. When every item in it is closed, close it and unpin
  it (`gh issue unpin N`: GitHub keeps a closed issue pinned); the next plan gets a new roadmap,
  pinned in its place. Find the current one with `gh issue list --state open --search
  "[ROADMAP] in:title"`.
- **The kanban is the GitHub Project "saldo"** (private, number 2, owner hernique33comiitei). Every
  issue of this repo is in it (its "Auto-add to project" workflow adds new ones; check with `gh
  project item-list 2 --owner hernique33comiitei`) and **always has Status and Priority set**:
  fill both when the issue is created and update them as the work moves, in the same step as the
  work. They live in the project, not in labels: in the browser, the issue's sidebar (Projects →
  saldo) edits them and the card moves on the board.
  - Status: `Backlog` (planned, not next) → `Ready` (the next few in the roadmap, nothing they
    depend on still open) → `In progress` (set when starting it; one task at a time; the open
    roadmap stays here) → `In review` (a pull request open for it) → `Done`. The project's "Item
    closed" workflow moves a closed issue to Done (`Closes #N` included); check that it did.
  - Priority: `P0`/`P1`/`P2` = the body's "Prioridade" Alta/Média/Baixa (change both together).
    Bugs: `P0` for a wrong number or something that breaks for the user, `P1` for the demo or
    looks, `P2` for the rest.
  - From the terminal (`gh` needs the `project` scope): the item id from `gh project item-list 2
    --owner hernique33comiitei --format json`, the field and option ids from `gh project
    field-list 2 --owner hernique33comiitei --format json`, then `gh project item-edit
    --project-id PVT_kwHOBmyJIM4BubJS --id <item> --field-id <field> --single-select-option-id
    <option>`.
- **Milestones group issues by subject**, an area of the app or a theme ("Cartões", "Extrato",
  "Visão geral", "Planejamento", "Relatórios e exportação", "Privacidade"), never by order or
  phase ("Parte 3", "Fase 1", "v0.2"): the order lives in the roadmap, and a subject outlives any
  plan. Put a new issue in the subject that fits; create a milestone only for a subject none
  covers, named by it, with a one-line description.
- **Titles: `[TYPE] - summary`**, e.g. `[FEAT] - Orçamento por categoria`. The summary in
  Brazilian Portuguese, starting with a capital letter, no trailing period, no area prefix
  ("Extrato: …"; the milestone says it). The types are the commit types in capitals, with `BUG`
  for `fix`, plus `DEMO` and `ROADMAP`:
  - `FEAT` something new for the user · `BUG` something broken or a wrong value · `UI` look and
    layout, no new behavior · `WIDGET` the Plasma widget · `DEMO` the demo data · `I18N`
    translations · `DOCS` README, CLAUDE.md, the setup guide's texts · `TEST` tests and test
    tools · `CI` workflows · `PACKAGING` spec, debian, metainfo, APK · `REFACTOR` code with no
    visible change · `CHORE` cleanup, dependencies · `ROADMAP` the pinned roadmap only.
- **Issues are public: no sensitive data in them**, not in the title, body, comments or pictures.
  Never real balances or amounts, names of merchants or people from the user's accounts, CPF/CNPJ,
  account numbers, Pluggy item IDs, Client ID/Secret, API keys, or logs and screenshots with real
  data. Use the demo's numbers (`saldo --demo`) or made-up ones, and read the body again before
  creating it.
- Written in Brazilian Portuguese, like the issue forms (they face users on GitHub); code names stay
  as they are.
- **Follow the issue form even with `gh`.** `gh issue create` does not render the YAML forms in
  `.github/ISSUE_TEMPLATE/`, so write the body as the form would: each field as a `### <label>`
  section, in the form's order, and the label the form adds. Planned work: `tarefa.yml` (Contexto,
  O que fazer, Como fazer, Fora do escopo, Critérios de aceite, Como testar, Onde, Prioridade, Depende
  de), `--label tarefa` and a milestone. Bugs: `problema.yml`, `--label bug`. Ideas: `ideia.yml`,
  `--label enhancement`. For example: `gh issue create --title "[FEAT] - Orçamento por categoria"
  --label tarefa --milestone "Planejamento" --body-file body.md`.
- The commit that finishes a task ends its body with `Closes #N` (GitHub closes the issue when it
  reaches `main`); then tick it in the roadmap.
- Only the personal account (`gh auth status`: hernique33comiitei).

## Build / run / test

- Build + install to `~/.local`: `./install.sh` (installs the missing deps of the spec with `dnf`,
  builds, installs, and writes `~/.config/plasma-workspace/env/saldo.sh` so plasmashell finds the
  QML plugin). `./install.sh --restart-plasma` also reloads the panel; `--deps-only` only installs
  the deps (a new developer's setup). `./uninstall.sh [--purge]` reverts it.
- **Dependencies live in the packaging files only:** `packaging/fedora/saldo.spec`
  (`BuildRequires`, `Requires`) and `debian/control` (`Build-Depends`, `Depends`). CI installs from
  them (`dnf builddep`, `mk-build-deps`), `install.sh` reads the spec, the README points to `dnf
  builddep` / `apt build-dep .`, and CMake's `feature_summary` names whatever is missing. A new
  dependency goes into both files (and `find_package` in CMake), nowhere else. On Android, Craft
  builds what the blueprint (`craft/saldo/saldo.py`) lists.
- Dev build + tests:
  `cmake -B build -G Ninja -DBUILD_TESTING=ON && cmake --build build && QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure`
- Demo data (no account needed): `build/bin/saldo --demo [--page overview|accounts|cards|transactions|investments|recurring|settings|setup|about]`.
  The demo uses its own files (`demo.sqlite`, `saldo-demorc`) and never touches the keyring.
  It is dated from the day it is made, and made again on another day or by another version
  (`Database::refreshDemo`): made only once, it kept its first day's "today" on the phone.
  Its random draws are statements of their own, in a fixed order: as arguments of one call
  GCC drew them right to left and Clang (Android) left to right, so the phone's demo had other
  purchases (a bookstore that came out as recurring).
- Smoke test: `QT_FORCE_STDERR_LOGGING=1 QT_QPA_PLATFORM=offscreen timeout 5 build/bin/saldo --demo`
  must print no QML warnings. The only expected line is Kirigami's own
  "Created graphical object was not placed in the graphics scene" (from `PageRow.qml`).
- Qt logs go to journald when stderr is not a terminal; set `QT_FORCE_STDERR_LOGGING=1`.
- Screenshots: `SALDO_SCREENSHOT=out.png SALDO_SCREENSHOT_SIZE=1100x820 QT_QUICK_BACKEND=rhi QT_QPA_PLATFORM=offscreen build/bin/saldo --demo --page cards`.
  Without `QT_QUICK_BACKEND=rhi` the offscreen software renderer draws no KQuickCharts charts.
  AppStream/README screenshots live in `data/screenshots/`: Brazilian Portuguese (`LANGUAGE=pt_BR
  LC_ALL=pt_BR.UTF-8`, run from a `cmake --install` prefix listed in `XDG_DATA_DIRS` so `saldo.mo`
  is found), the dark Breeze colors (a scratch `XDG_CONFIG_HOME` holding only a copy of
  `kdeglobals` + `plasmarc`) and a fresh demo cache. The Android ones (`android-*.png`: overview,
  transactions, cards) come from the phone, `tools/phone-test.sh run --demo --page <p> --theme
  dark` + `shot`, with the app in Portuguese and Android's demo status bar on (`adb shell am
  broadcast -a com.android.systemui.demo -e command enter`, then `clock -e hhmm 1000` and
  `notifications -e visible false`; `exit` afterwards), so no real notification gets in, resized
  to 540 px wide. The widget shot is `FullRepresentation.qml`
  loaded in a plain `Window` whose id is `root` (with `expanded`, `showInvestments`,
  `needsAttention`), grabbed with `QQuickWindow::grabWindow()`.
- Widget without touching the session: `cmake --install` into a temp prefix, then run
  `plasmawindowed io.github.hernique33comiitei.saldo` with `QML_IMPORT_PATH=<prefix>/lib64/qml`,
  `XDG_DATA_DIRS=<prefix>/share:/usr/share`, `SALDO_DEMO=1`, offscreen; write the log to a file
  and grep it (load errors appear as `kf.plasma.quick: error when loading applet`).
- **Phone tests (adb): the standard check for anything that runs on Android.** The desktop's
  mobile mode (`QT_QUICK_CONTROLS_MOBILE=1`, see Phones) is only a first look: Android-only
  behavior (Qt's Android theme fonts, the system bars, libintl-lite's plurals) shows on the device
  alone, and 0.0.7/0.0.8 shipped font bugs no desktop check could see.
  - One-time setup: `sudo dnf install android-tools`; on the phone, Developer options → USB
    debugging (Xiaomi/MIUI also needs "Install via USB", which asks for a Mi account, and
    "USB debugging (Security settings)"; MIUI also asks on the screen to confirm each install);
    connect it, accept the prompt; `adb devices` lists it as `device`.
  - Build the test app: `tools/build-apk.sh --docker --dev` →
    `dist/saldo-<ver>-arm64-v8a-dev.apk`, "Saldo (dev)", id
    `io.github.hernique33comiitei.saldo.dev` (`SALDO_APK_DEV=1` in `android/build.gradle`). It
    installs next to the real app and never touches it or its data, and it is already signed
    with a dev key kept in the Craft cache (no password, the next dev build updates it). Anyone
    can test this way; the release key only signs releases (GitHub Actions). It is debuggable:
    Qt only passes an adb start's `applicationArguments` (`--demo`, `--page`, `--theme`) to
    debuggable apps (a release build silently ignores them), and `adb shell run-as` reaches its
    files (`lang` writes the demo config; `qt-reserved-files/android-style/` holds the theme
    copies).
  - `tools/phone-test.sh install` → `smoke` (demo run, no QML warnings in the app's log) →
    `matrix` (overview and transactions with demo data, in Portuguese, for phone light/dark × app
    system/light/dark, in `dist/phone-shots/`): look at every shot; the six of a page differ in
    colors only, never in text sizes or layout. `smoke` only flags warnings from Qt and the app
    (logcat tags `default`, `qml`, `saldo`, `kf.*`, `qt.*`), minus Kirigami's expected PageRow line. For anything else: `run --demo --page <p>
    [--theme system|light|dark]`, then `shot <png>` (scroll with `adb shell input swipe`);
    `night yes|no|auto` sets the phone's dark mode; `lang pt_BR|en|system` the demo runs'
    language; `log` prints the app's messages. `--theme` (Android only) applies to that run and
    leaves Settings alone.
  - The phone must be unlocked (a PIN lock cannot be passed): the script wakes it, stops with a
    message when it is locked (instead of black screenshots), and `matrix` keeps the screen on
    while it runs (`svc power stayon usb`), restoring the setting and the dark mode afterwards.
  - Shots use `--demo` (made-up numbers): the real data never goes into files.
- **Package smoke test per distribution (always, for every release):** `tools/test-package.sh
  <image> [dir]` installs the package built for that release (`tools/build-packages.sh`) in a clean
  container, checks `saldo --version`, then runs `QT_QPA_PLATFORM=offscreen
  QT_FORCE_STDERR_LOGGING=1 timeout 10 saldo --demo --page <p>` for every page (and the gallery),
  failing on any QML warning but Kirigami's known PageRow line. It loads all the QML with that
  release's Qt and Kirigami: the first run caught `Kirigami.Theme.fixedWidthFont` missing in
  Debian 13's Kirigami 6.13 (Settings and the setup guide). `SALDO_TEST_SHOTS=<dir>` also saves a
  screenshot of each page. The release workflow runs it on every supported release (`test` job)
  and only publishes when all pass; run it locally before tagging when packaging, dependencies,
  QML or the C++ APIs used change. The Plasma widget is not in it yet (it would need Plasma in
  the container; see "Widget without touching the session").
- Translations: `po/Messages.sh` regenerates `po/saldo.pot` and merges into `po/pt_BR.po`;
  translate the new entries and check with `msgfmt --check --statistics -o /dev/null po/pt_BR.po`.

## Layout

- `src/core/` — shared library `saldocore` + QML module `org.saldo.core` (plugin
  `libsaldocoreplugin.so`), used by the app and the widget. Exposed with `QML_ELEMENT` /
  `QML_SINGLETON`:
  `PluggyClient` (HTTP, auth, paging, retries), `PluggyParser` (JSON → records, sign convention),
  `Database` (SQLite cache, per-thread connections, change stamp), `SyncManager` (sync flow,
  timer, lock), `Credentials` + `SecretStore` (keyring), `Config` (QSettings, file-watched),
  `FinanceSummary` + `CardTotals` + `computeCardBill` (`cardbills.cpp`) (headline numbers, card
  bills), `Recurring` (`recurring.cpp`: recurring charges), `Money` (formatting), `Categories`,
  `Paths` (every file location), `Launcher`
  (widget → app), `DemoData`, `logging` (category `saldo`), `models/` (`QAbstractListModel`s on
  `RowListModel`).
  `src/core/qml/` — components shared with the widget (`MoneyLabel`, `LimitBar`, charts, rows) and
  `chartscale.js` (round value axes).
- `src/app/` — Kirigami app: `main.cpp`, `Main.qml`, `pages/`, `components/`, QML module `org.saldo`;
  `src/app/ui/` — the design system, QML module `org.saldo.ui` (see Design system).
  `SetupPage` is the step-by-step Meu Pluggy guide; it opens by itself on first run (no
  credentials/items) and from the drawer, Settings and the widget (`Launcher.openApp("setup")`).
  Step progress that can't be inferred lives in `Config.setupStep`.
- `plasmoid/` — Plasma widget package (QML only; imports `org.saldo.core`).
- `tests/` — `coretest` (parser, cache, totals) and `pluggyclienttest` (client vs. a fake Pluggy).
- `data/` — `.desktop` template, AppStream metainfo, `icons/`, `screenshots/`.
- `packaging/fedora/` — `.spec`. `debian/` — deb packaging. `po/` — translations.
- `android/` — APK manifest, `build.gradle` and adaptive icon (used by `ecm_add_android_apk`).
  `craft/saldo/` + `.craft.ini` — KDE Craft blueprint and overrides for the Android build.
- `tools/bump-version.sh` — version sync (see Releases). `tools/phone-test.sh` — tests on the
  phone over adb (see Build / run / test). `tools/build-packages.sh` — RPM/DEB per distribution
  release, `tools/test-package.sh` — their smoke test, `tools/check-platforms.sh` — the README's
  platform tables (see Packaging gotchas, Supported platforms). `tools/check-ui.sh` — the design
  system rule.

## Meu Pluggy facts the code relies on

- `POST /auth {clientId, clientSecret}` → `apiKey`, valid 2 h (renewed at 110 min, and once on 401).
  HTTP 429 → wait `Retry-After`. All calls send `X-API-KEY`.
- Item listing is not available for Meu Pluggy (`GET /v2/items` → 403): the user pastes item IDs
  (max 5). Authorizations last one year (`consentExpiresAt`, warned 30 days ahead); renewing may
  change the item ID.
- Pluggy refreshes Meu Pluggy items daily and they cannot be forced (`PATCH /items` does not
  apply), so "Refresh" only re-reads Pluggy. Unchanged `lastUpdatedAt` → the item is skipped.
- `GET /v2/transactions` also takes `createdAtFrom` (when Pluggy stored the row), but a new or
  renewed item stores its whole history that day. Not used: on 2026-12-01 no bank row had
  reached Pluggy more than 7 days after its date (cards are covered by `cardRereadFrom()`).
- Endpoints: `GET /items/{id}`, `GET /accounts?itemId` (paged, 500/page),
  `GET /v2/transactions?accountId&dateFrom` (cursor `next`; the page-based `/transactions`
  retires on 2026-12-31), `GET /bills?accountId`, `GET /investments?itemId`, `GET /categories`.
  Bills and investments are optional: errors there are logged, not shown.
- Incremental sync re-fetches the last 7 days of each account and replaces that window
  (`Database::replaceTransactions`), dropping pending movements that vanished upstream. Cards
  re-fetch the whole open bill (from a week before the last closing, at most 2 months:
  `cardRereadFrom()`): in Nov 2026 Pluggy had no PicPay card purchases after the 9th for three
  weeks, while the item updated daily and the limit used grew; purchases that arrive that late
  with their own dates would fall outside a 7-day window and never be fetched. They also reach
  back to their oldest PENDING row (installments to come carry the purchase day), so a pending
  copy that posts under another ID is dropped. The window compares Pluggy's own date
  (`source_date`), never the shifted `date`.
- **Confirmed with real data:** amounts are in reais (not cents); bank movements come signed
  (DEBIT negative), card purchases come positive (hence `normalizedAmount`); a card account's
  `balance` is the whole debt. To check, *Settings → Local data → Export…* (`PluggyExport`)
  saves every object exactly as Pluggy sent it.
- **Data export** (`pluggyexport.cpp`): the cache keeps each object's JSON (`raw`, transactions
  and categories included) and the export turns it into one CSV per kind of object inside a .zip
  (KArchive): nested fields become path columns (`creditData.creditLimit`), lists of objects child
  tables linked by the parent's id (`bills.financeCharges.csv`, `billId`). RFC 4180, UTF-8 with a
  BOM, values as Pluggy sent them (dot decimals, ISO dates), plus a translated read-me. It replaced
  a page that showed the JSON on screen. The save dialog is Qt Quick's `FileDialog` (KDE's own on
  Plasma, Android's "save to", which returns a `content://` URI that `QFile` writes through the
  storage access framework). Demo records carry Pluggy-style JSON too (`withRaw()` in `demodata.cpp`).

## Releases (GitHub Actions → GitHub Releases)

Distribution is RPM (Fedora) + DEB (Ubuntu/Debian) + APK (Android, arm64-v8a), built by
`.github/workflows/release.yml`. Every release must carry all three: the build jobs only upload
artifacts, and a final `publish` job (the only one with write permission) creates the release
once all three built, with the top `debian/changelog` entry as its text.

- **The trigger is a tag `v*`, not a commit.** Pushing to `main` — even bumping the version — never
  builds a release. A release happens only when a `vX.Y.Z` tag is pushed.
- **CI** (`.github/workflows/ci.yml`, every push to `main` and every pull request): builds in a
  `fedora:44` container with the spec's dependencies, runs ctest (check-ui included) and msgfmt,
  and loads every demo page failing on QML warnings. The README's CI badge shows it.
- The version only names the package — it does **not** trigger anything, but it **must match the tag**:
  the workflow's first job (`check`) fails when the tag, CMake, spec, `debian/changelog` and the
  metainfo `<release>` disagree.
- A tag name can't be reused for a new release; cut a new number.

### Version: single source of truth

`CMakeLists.txt` `project(saldo VERSION x.y.z)` is the one place the version is defined. The app
and the core derive it at build time (`SALDO_VERSION`), the widget's `metadata.json` is configured
from it, and the APK gets `versionName` from ECM's `ecm-version.gradle` (`versionCode` is a
timestamp, so it always grows). The packaging/metadata files (RPM spec, `debian/changelog`,
AppStream metainfo, `.po` header) are read by external tools that can't import the CMake value, so **`tools/bump-version.sh` propagates it to all of them** — never edit the version in
those files by hand. Run it with no argument to re-sync them to the current CMake version.

What the script does, from the `X.Y.Z` argument (or the current CMake version when none is given):

1. **CMakeLists.txt** — rewrites the number in `project(saldo VERSION ...)`.
2. **RPM spec** — updates `Version:` and prepends a `%changelog` entry.
3. **AppStream metainfo** — prepends a `<release version="X.Y.Z" date="…">`.
4. **debian/changelog** — prepends a `saldo (X.Y.Z-1) …` block.
5. **po/pt_BR.po** — updates the `Project-Id-Version` header.

Releases **always** ship a curated, user-facing changelog — not the raw commit list. Pass a notes
file (one line per entry) as the 2nd argument: `tools/bump-version.sh X.Y.Z <notes-file>`; the same
lines land in all three changelogs. Without it the script drafts the list from commit subjects
since the last tag — only a starting point to curate from. Steps 2–4 are idempotent.

### Cut a new version

Just ask — **"suba a versão X.Y.Z"** / **"release X.Y.Z"** (or `/release`) — and the **`release`
skill** (`.claude/skills/release/`) runs the whole flow. By hand:

1. Write a curated changelog to a notes file, then `tools/bump-version.sh X.Y.Z <notes-file>`.
2. Review (`git diff -- debian/changelog`), then `git commit -am "chore: release X.Y.Z"`.
3. `git tag vX.Y.Z && git push origin main vX.Y.Z` → CI builds RPM + DEB + APK and attaches them.

### Packaging gotchas

- Fedora `kf6-kirigami-devel` → Debian/Ubuntu **`libkirigami-dev`** (not `libkf6kirigami-dev`;
  `kirigami2-dev` is KF5). i18n/coreaddons follow `libkf6*-dev`.
- The QML plugin is built as `libsaldocoreplugin.so` on purpose: `KDECMakeSettings` empties the
  module prefix, but the QML engine only loads `lib<name>.so` from `qmldir`.
- The plugin gets an `$ORIGIN` RPATH to `libsaldocore` only for non-system prefixes (`~/.local`);
  distro packages need none (keeps rpmbuild's check-rpaths quiet).
- QML is compiled with `QT_QMLCACHEGEN_ARGUMENTS --only-bytecode` (core and app). qmlcachegen's
  C++ (AOT) output calls Qt private API, which made the RPM require
  `libQt6Qml.so.6(Qt_6.x_PRIVATE_API)` — every Fedora Qt minor update would then block
  `dnf upgrade`. Check with `rpm -qp --requires <rpm> | grep PRIVATE_API` (must print nothing).
- Local RPM check without a tag: tar the tree as `saldo-<ver>/` into `SOURCES/` and run
  `rpmbuild -bb --nodeps --define "_topdir <dir>" packaging/fedora/saldo.spec` (runs the tests
  in `%check`).
- `~/.local` installs need `QML_IMPORT_PATH` for plasmashell (handled by `install.sh`); RPM/DEB
  install into the system QML dir and need nothing. `install.sh` takes the QML dir from
  `build-user/install_manifest.txt`: `KDE_INSTALL_QMLDIR` is **empty** in `CMakeCache.txt` (ECM
  computes the default in a normal variable). Reading the cache once set the path to
  `~/.local/` and the widget failed with `module "org.saldo.core" is not installed`.
- The `.desktop` `Exec=` is the absolute binary path for non-`/usr` prefixes (`~/.local/bin` is
  not always in the Plasma session's PATH).
- **One package per distribution release**, built in a clean container of it by
  `tools/build-packages.sh <image>…` (the release workflow runs it once per matrix entry, and it
  is the way to check a target locally): RPMs for `fedora:42`, `fedora:43`, `fedora:44` (build deps
  from the spec via `dnf builddep`; an RPM only installs on the Fedora it was built on or newer, so
  Fedora 44's also covers 45), DEBs for `debian:13` and `ubuntu:26.04` (build deps from
  `debian/control` via `mk-build-deps`), named with the distribution
  (`saldo_X.Y.Z-1-debian13_amd64.deb`) since each one gets its own; Debian 13's also installs on
  testing, Ubuntu 26.04's on 26.10. The floor is Qt 6.8 and KDE Frameworks 6.13 (Debian 13):
  KColorScheme 6.19's `activateSchemeId` has a fallback (`colorscheme.cpp`), and QML reads
  `SafeArea` (Qt 6.9) through `?.`/`??`. Debian 12 and Ubuntu 22.04/24.04 have no KDE Frameworks
  6 (Qt 6.2–6.4): not supported. Drop a release from the matrix when it reaches end of life
  (its mirrors move to the archive and the build breaks); add the new one when it comes out.
  Fedora 42 was already end of life when added (0.1.0, on request, while its mirrors last); 43
  follows about a month after Fedora 45's release. Debug packages (`-debuginfo`, `-dbgsym`) are
  left out.
- The deb's runtime package names (`qt6-svg-plugins`, `qml6-module-org-kde-quickcharts`,
  `libqt6sql6-sqlite`) were not verified locally; the first release run confirms them.

### Android APK

- Built like KDE's own CI: KDE Craft inside `invent-registry.kde.org/sysadmin/ci-images/android-qt611`,
  with Qt/KF6 prebuilt from KDE's Craft cache. `tools/build-apk.sh --docker` does it locally
  (cache in `~/.cache/saldo-craft`) and in the `apk` release job; output in `dist/`.
- Craft finds the app through `android.app.lib_name` (literally `saldo`) in
  `android/AndroidManifest.xml`; the blueprint is copied into `craftmaster/blueprints/saldo/`.
- Validated locally on 2026-11-21: Qt/KF6 come from the cache (`files.kde.org/craft/Qt6/26.10/android/clang/arm64`);
  only Saldo compiles (~35 s), packaging ~1 min; the APK is ~37 MB.
- Gotchas met on the way: the blueprint must declare `svnTargets`/`defaultTarget` itself
  (`setDefaultValues()` needs the `version.ini` that only exists inside craft-blueprints-kde);
  `QT_NO_GLOBAL_APK_TARGET_PART_OF_ALL ON` keeps `qt_add_executable`'s own APK step out of the
  build (it failed with "Cannot find application binary"); the container runs as the image's own
  user, whose uid changes with the image (1001, then 1000 since Dec 2026), so the script sets git
  `safe.directory`, hands what an older image left in the cache and `dist/` to the current user
  (a root container, `chown -h`: the build tree has dangling links), and `dist/` files end up
  owned by that uid on the host.
- **System bars:** the window has `Qt.ExpandedClientAreaHint` on Android, so it is drawn behind
  the status and navigation bars (transparent) and Kirigami pads its header and tabs by the safe
  areas; Qt sets the bars' icons from the app's color scheme (see Color theme). The splash
  background is `@color/saldo_splash_background`, dark in `values-night`.
- **Same fonts in light and dark:** Qt's copy of the Android theme (`extract_android_style` =
  `minimal`) gives the text its Android sizes; without it Qt falls back to much larger fonts
  (`none` made everything, tabs included, too big). Qt keeps one copy per mode in
  `ANDROID_STYLE_PATH` (`style.json`, `darkUiMode/style.json`) and only extracts the phone's mode,
  before `main()`. With the app set to the other mode in Settings, Qt found no copy: the controls
  grew while Kirigami's text (tabs), read at startup, did not. `main.cpp` copies the existing one
  to the missing mode before `QGuiApplication` (sizes do not depend on the mode; colors come from
  Breeze).
- **Plurals:** Craft builds KI18n on Android with libintl-lite, which has no plural forms
  (`ngettext` looks up the singular or the plural msgid by `n == 1` and never finds a `.mo`
  plural entry), so every `i18np` came out in English ("5 accounts"). On Android
  `SaldoTranslations.cmake` compiles the `.po` through `cmake/split_plurals.py`, which turns each
  plural entry into two plain ones (singular → `msgstr[0]`, plural msgid → `msgstr[1]`).
  Checked against libintl-lite itself (commit `ba15146`, the one Craft pins).
- **Splash screen:** the manifest keeps Qt's splash (`android/res/drawable/splash.xml`, the app icon
  on the pages' background) up with `splash_screen_sticky`; `main.cpp` hides it after a frame drawn
  once `Main.qml`'s `pageReady` is true (5 s fallback). Without it the phone showed an empty header
  for a moment: Qt shows the window before the first page is laid out.
- `libsaldocore` has no SOVERSION on Android (APKs only take unversioned `.so`). The app links
  `Qt6::Svg` (icons) and `OpenSSL::SSL` (Qt loads OpenSSL at runtime for HTTPS) on Android.
- **Signing:** KDE signs on its own server, we can't. `tools/sign-apk.sh` runs zipalign +
  apksigner with the release keystore from the secrets `ANDROID_KEYSTORE_BASE64` +
  `ANDROID_KEYSTORE_PASSWORD` (optional `ANDROID_KEY_ALIAS`, default `saldo`;
  `ANDROID_KEY_PASSWORD`, default = store password). Create the keystore once with
  `tools/create-android-keystore.sh` (kept in `~/.local/share/saldo-signing/`, never in git).
  Without the secrets the job still ships an APK, signed with a throwaway key and named
  `*-debug-key.apk`; it installs, but can't update a previous install in place.

### Supported platforms (README "Onde roda")

The README tables come from installing the release packages in clean containers (`dnf install` /
`apt install` of the `.rpm`/`.deb`, then `saldo --version`) and from the APK's `minSdkVersion`
(`aapt2 dump badging`: 28 = Android 9): `tools/check-platforms.sh X.Y.Z` does it all from the
published release. One column per series (`Saldo 0.1.x`…), added by the release skill for each new
X.Y.0; re-run it and update the tables whenever a build image changes (the Fedora pin, the Ubuntu
container, Qt/KF versions). The platform badges at the top of the README (Fedora, Debian, Ubuntu,
Android, Plasma) and its install table repeat the matrix: change them with it. Checked with v0.0.3: Fedora
44/45, Ubuntu 26.04/26.10 and Debian testing install; Fedora 43, Ubuntu 24.04 and Debian 13 do not.

### Install for users

- Fedora: `sudo dnf install <release-url>/saldo-<ver>-1.fc<NN>.x86_64.rpm`
- Ubuntu/Debian: download the `.deb`, then `sudo apt install ./saldo_<ver>-1_amd64.deb`
- Android: download `saldo-<ver>-arm64-v8a.apk` on the phone and open it (allow installing
  from that app/browser when asked).
