qt_add_executable(aether-settings
    main.cpp
)

qt_add_qml_module(aether-settings
    URI Aether.SettingsApp
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/SettingsApp"
    SOURCES
        SystemInfoHelper.h
        SystemInfoHelper.cpp
        NetworkManagerHelper.h
        NetworkManagerHelper.cpp
        KeyboardLayoutHelper.h
        KeyboardLayoutHelper.cpp
    QML_FILES
        SettingsWindow.qml
)

target_compile_definitions(aether-settings PRIVATE
    AETHER_QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/qml"
)

target_link_libraries(aether-settings PRIVATE
    Qt6::Core
    Qt6::DBus
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    Qt6::Network
    KF6::ConfigCore
    aether_design_system
    aether_components
)

install(TARGETS aether-settings RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

# Ship the QML module with the executable so that the installed binary is self-sufficient.
install(DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/SettingsApp"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/qml/Aether"
)

aether_alias_qml_plugin_with_lib_prefix(aether-settings)
