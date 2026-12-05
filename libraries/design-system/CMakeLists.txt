set_source_files_properties(Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
)

qt_add_qml_module(aether_design_system
    URI Aether.DesignSystem
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/DesignSystem"
    SOURCES
        AetherSettings.h
        AetherSettings.cpp
    QML_FILES
        Theme.qml
        ThemeColors.qml
        ThemeTypography.qml
        ThemeSpacing.qml
        ThemeRadius.qml
        ThemeMotion.qml
)

target_link_libraries(aether_design_system
    PRIVATE Qt6::Core Qt6::Gui Qt6::Quick Qt6::Qml
)

# The plugin is installed three levels deeper: <libdir>/qml/Aether/DesignSystem/.
set_target_properties(aether_design_systemplugin PROPERTIES INSTALL_RPATH "$ORIGIN/../../..")

install(TARGETS aether_design_system aether_design_systemplugin
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)
install(DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/DesignSystem"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/qml/Aether"
)

aether_alias_qml_plugin_with_lib_prefix(aether_design_system)
