# Saldo's design system: QML module org.saldo.ui, its tokens and the
# components the pages use (`import org.saldo.ui as UI`). Static, linked into
# the app (main.cpp imports its plugin), so nothing more to install or package.
set(SALDO_UI_QML_FILES
    Tokens.qml
    Platform.qml
    Card.qml
    IconBadge.qml
    Badge.qml
    Chip.qml
    TabBar.qml
    DrawerItem.qml
    PageTitle.qml
    SectionHeader.qml
    Menu.qml
    ListRow.qml
    FormLayout.qml
    SummaryHeader.qml
    FieldBackground.qml
    SheetBackground.qml
    SheetStyle.qml
    TextField.qml
    TextArea.qml
    PasswordField.qml
    SearchField.qml
    Button.qml
    PillBackground.qml
    PillContent.qml
    IconButton.qml
    RoundButtonBackground.qml
    PhoneChrome.qml
    SidebarChrome.qml
    Switch.qml
    Select.qml
    NumberField.qml
    Banner.qml
    Callout.qml
    StatTag.qml
    InfoRow.qml
    EmptyState.qml
    BusyIndicator.qml
    Sheet.qml
    ConfirmSheet.qml
    Toast.qml
)
set_source_files_properties(Tokens.qml Platform.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(saldoui
    STATIC
    URI org.saldo.ui
    VERSION 1.0
    # Under its URI path, so qmllint and the engine find it from the build tree.
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/org/saldo/ui
    QML_FILES ${SALDO_UI_QML_FILES}
)

# Bytecode only (see src/core/CMakeLists.txt): no Qt private API dependency.
set_target_properties(saldoui PROPERTIES QT_QMLCACHEGEN_ARGUMENTS "--only-bytecode")
