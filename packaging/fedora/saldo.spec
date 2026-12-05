Name:           saldo
Version:        0.2.2
Release:        1%{?dist}
Summary:        Personal finances from Open Finance (Meu Pluggy): KDE app and Plasma widget

License:        MIT
URL:            https://github.com/hernique33comiitei/saldo
Source0:        %{url}/archive/v%{version}/%{name}-%{version}.tar.gz

BuildRequires:  cmake
BuildRequires:  ninja-build
BuildRequires:  gcc-c++
BuildRequires:  extra-cmake-modules
BuildRequires:  gettext
BuildRequires:  desktop-file-utils
BuildRequires:  appstream
BuildRequires:  qt6-qtbase-devel
BuildRequires:  qt6-qtdeclarative-devel
BuildRequires:  kf6-kirigami-devel
BuildRequires:  kf6-ki18n-devel
BuildRequires:  kf6-kcoreaddons-devel
BuildRequires:  kf6-karchive-devel
BuildRequires:  kf6-kcolorscheme-devel
# KColorScheme's CMake config needs these; its -devel package does not pull them.
BuildRequires:  kf6-kconfig-devel
BuildRequires:  kf6-kguiaddons-devel

# Runtime libraries (Qt6/KF6) are picked up automatically from the ELF, but the
# QML modules and image plugins are dlopened, so require them explicitly.
Requires:       qt6-qtdeclarative
Requires:       qt6-qtsvg
Requires:       kf6-kirigami
Requires:       kf6-ki18n
Requires:       kf6-kcoreaddons
Requires:       kf6-kquickcharts
# KDE look outside Plasma (GNOME etc.): the org.kde.desktop Qt Quick style and
# the Breeze icons the UI uses. Plasma brings both; nothing else does.
Requires:       kf6-qqc2-desktop-style
Requires:       breeze-icon-theme
# The keyring is driven through secret-tool (shipped by libsecret).
Requires:       libsecret
# The Plasma widget (optional: the app works on its own).
Recommends:     plasma-workspace
Recommends:     kf6-kcmutils

%description
Saldo shows bank balances, credit card limits, card bills, investments and
transactions from Open Finance Brasil, through the free Meu Pluggy personal-use
API, as a Kirigami app and a Plasma 6 widget. Brazilian banks only. Credentials
stay in the system keyring and data is cached locally.

%prep
%autosetup -n %{name}-%{version}

%build
%cmake -GNinja
%cmake_build

%install
%cmake_install
%find_lang saldo

%check
desktop-file-validate %{buildroot}%{_datadir}/applications/io.github.hernique33comiitei.Saldo.desktop
appstreamcli validate --no-net %{buildroot}%{_metainfodir}/io.github.hernique33comiitei.Saldo.metainfo.xml || :
export QT_QPA_PLATFORM=offscreen
%ctest

%files -f saldo.lang
%license LICENSE
%doc README.md
%{_bindir}/saldo
%{_libdir}/libsaldocore.so.0
%{_libdir}/libsaldocore.so.%{version}
%{_qt6_qmldir}/org/saldo/
%{_datadir}/plasma/plasmoids/io.github.hernique33comiitei.saldo/
%{_datadir}/applications/io.github.hernique33comiitei.Saldo.desktop
%{_metainfodir}/io.github.hernique33comiitei.Saldo.metainfo.xml
%{_datadir}/icons/hicolor/scalable/apps/saldo.svg
%{_datadir}/icons/hicolor/scalable/apps/saldo-symbolic.svg

%changelog
* Sat Dec 05 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.2.2-1
- On Android, the overview's spending categories sit closer together, and so do a card's bills and the links on the About page
- The card page no longer explains what "Used" means under the limit bar: the line beside it already shows what is used and what is available

* Fri Dec 04 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.2.1-1
- Fixed: going back to the overview no longer freezes the app for seconds with a few thousand transactions, mostly on Android; the main pages also keep the month and the filters you picked
- Fixed on Android: the details of a transaction or a recurring charge and the license text stay inside the screen, with no sideways scrolling and the same side margins as the pages
- Recurring charges no longer show notices about price increases

* Fri Dec 04 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.2.0-1
- Recurring charges (Planning, Recurring): your subscriptions and bills are found by themselves, with what they cost per month and per year, a warning when one gets more expensive, and a switch for one that has ended
- The overview shows how much of the month's income you kept, where the expenses are heading at the current pace and what is left after the next bills; each category is compared with the month before and opens its transactions beside the overview
- On the desktop, the overview's credit limit and spending cards are redesigned, with a hint on how much of the limit is in use
- Credit cards: a chart of the last bills, the transactions of each bill, the change from the previous bill and how long ago an unpaid bill was due
- Transactions: filter by category, see the totals of the filters as tags, and each installment as a badge after the description
- Hide the amounts on every page with the eye button (Ctrl+H on the desktop)
- Export everything Pluggy sent as CSV tables in a zip (Settings, Local data), in place of the raw data page
- Connections without a name of their own are named after their bank
- Fixed: installments still to come no longer count in the open card bill, the month totals or the statement, and the whole open bill is read again on every sync, so card purchases that reach Pluggy late show up
- Fixed: transfers between your own accounts are paired more accurately, and card limits and investments that Pluggy leaves out are kept
- Fixed on Android: the local data could fail to rebuild after an update ("disk I/O error"), and several texts and cards were cut on small screens
- The demo is dated from the day you open it and is the same on Android and on the desktop

* Sat Nov 28 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.1.1-1
- The Plasma widget no longer blinks in the system tray while Pluggy has a temporary outage (HTTP 5xx, no network): it keeps the red dot and the message in its tooltip, and only asks for attention when you need to act, such as reconnecting a bank or fixing the credentials

* Thu Nov 26 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.1.0-1
- A new look on Android: a flat header with large titles, tabs with a highlighted pill, a wider drawer and borderless cards
- On Android, the overview starts with your balance and the month's income and expenses, picks the month from chips and shows spending per category as bars
- On Android, Transactions filters with chips and shows the totals as tiles; accounts, cards, investments, settings and the setup guide follow the new look
- On Android, dialogs slide up from the bottom, close by dragging down, tapping outside or pressing back, and stay above the keyboard
- New packages for Fedora 42 and 43 and for Debian 13 (and testing), next to Fedora 44 and newer and Ubuntu 26.04 and newer; each release is now installed and opened on every one of them before it is published
- The desktop looks the same as before

* Mon Nov 23 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.0.10-1
- Pick a light or dark theme on the desktop too (Settings, Appearance); by default the app follows Plasma's colors, or the desktop's dark mode elsewhere, such as GNOME
- The sidebar reaches the bottom of the window on the desktop

* Mon Nov 23 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.0.9-1
- On Android, text keeps its normal size in the light and dark themes (0.0.8 made everything too big)

* Mon Nov 23 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.0.8-1
- On Android, the light and dark themes change only the colors: text sizes and layouts stay the same
- On Android, counts and times are translated ("5 contas", "há 3 dias" instead of "5 accounts", "3 days ago")
- The phone's header menu no longer draws a keyboard shortcut over the text

* Mon Nov 23 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.0.7-1
- On phones, the sections are tabs at the bottom, and the page buttons stay at the top
- Pull a page down to refresh it on the phone
- On Android, the app follows the phone's dark mode, with a Light/Dark choice in Settings
- On Android, the app is drawn behind the status and navigation bars, without black strips

* Mon Nov 23 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.0.6-1
- On Android, the app opens on its icon until the overview is ready, instead of showing an empty screen first

* Mon Nov 23 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.0.5-1
- Dates always read day/month/year, and month names, weekdays and categories follow the language chosen in the app, even when the phone is set to another language
- The whole app follows the chosen language, including the search field, the menu and the dialog buttons
- Numbers always use the Brazilian format, also for percentages and other currencies
- The month's income and expense totals stay side by side on phones
- The chart's month details no longer wrap the amounts

* Mon Nov 23 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.0.4-1
- Works on desktops without KDE Plasma, such as GNOME: the packages now bring the KDE style and the Breeze icons the app needs
- The app opens even when the KDE style is missing, with Qt's default look

* Mon Nov 23 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.0.3-1
- The overview footer shows the latest Pluggy update and the next one to come, even when one bank is late
- Clearer warning when Pluggy has not updated a bank for two days

* Mon Nov 23 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.0.2-1
- Choose the app language in Settings: system default, English or Português (Brasil)
- Portuguese description in the software center, saying the data comes from Open Finance Brasil
- Fixed the demo showing each example connection twice

* Mon Nov 23 2026 Henrique Oliveira <henriik.dev@gmail.com> - 0.0.1-1
- Bank balances, credit card limits, bills, investments and transactions from the free Meu Pluggy personal-use API
- Overview with next card bills, credit limit, spending by category, income and expenses and balance history, by month
- Card details with the open bill, the last closed bill and whether it was paid
- Transfers between your own accounts and card bill payments are not counted as income or expenses
- Plasma 6 widget for the panel or the system tray
- Step-by-step guide to connect Meu Pluggy; credentials stay in the system keyring

