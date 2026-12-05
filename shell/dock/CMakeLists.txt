qt_add_executable(aether-dock
    main.cpp
)

qt_add_qml_module(aether-dock
    URI Aether.Dock
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/Dock"
    SOURCES
        DockController.h
        DockController.cpp
        WindowTrackerModel.h
        WindowTrackerModel.cpp
    QML_FILES
        DockWindow.qml
    RESOURCES
        aether-logo.svg
)

target_compile_definitions(aether-dock PRIVATE
    AETHER_QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/qml"
)

target_link_libraries(aether-dock PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    Qt6::DBus
    LayerShellQt::Interface
    Plasma::KWaylandClient
    aether_design_system
    aether_components
)

install(TARGETS aether-dock RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

# Ship the QML module with the executable so that the installed binary is self-sufficient.
install(DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/Dock"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/qml/Aether"
)

aether_alias_qml_plugin_with_lib_prefix(aether-dock)
