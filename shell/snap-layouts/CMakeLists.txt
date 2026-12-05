qt_add_executable(aether-snap-layouts
    main.cpp
)

qt_add_qml_module(aether-snap-layouts
    URI Aether.SnapLayouts
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/SnapLayouts"
    SOURCES
        SnapController.h
        SnapController.cpp
    QML_FILES
        SnapWindow.qml
)

target_compile_definitions(aether-snap-layouts PRIVATE
    AETHER_QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/qml"
)

target_link_libraries(aether-snap-layouts PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    Qt6::DBus
    LayerShellQt::Interface
    aether_design_system
    aether_components
)

install(TARGETS aether-snap-layouts RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

# Ship the QML module with the executable so that the installed binary is self-sufficient.
install(DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/SnapLayouts"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/qml/Aether"
)

aether_alias_qml_plugin_with_lib_prefix(aether-snap-layouts)
