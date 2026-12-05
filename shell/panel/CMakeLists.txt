qt_add_executable(aether-panel
    main.cpp
)

qt_add_qml_module(aether-panel
    URI Aether.Panel
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/Panel"
    QML_FILES
        PanelWindow.qml
)

target_compile_definitions(aether-panel PRIVATE
    AETHER_QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/qml"
)

target_link_libraries(aether-panel PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    LayerShellQt::Interface
    aether_design_system
    aether_components
)

install(TARGETS aether-panel RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

# Ship the QML module with the executable so that the installed binary is self-sufficient.
install(DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/Panel"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/qml/Aether"
)

aether_alias_qml_plugin_with_lib_prefix(aether-panel)
