qt_add_executable(aether-store
    main.cpp
)

qt_add_qml_module(aether-store
    URI Aether.Store
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/Store"
    SOURCES
        StoreBackend.h
        StoreBackend.cpp
    QML_FILES
        StoreWindow.qml
)

target_compile_definitions(aether-store PRIVATE
    AETHER_QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/qml"
)

target_link_libraries(aether-store PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    aether_design_system
    aether_components
)

install(TARGETS aether-store RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

# Ship the QML module with the executable so that the installed binary is self-sufficient.
install(DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/Store"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/qml/Aether"
)

aether_alias_qml_plugin_with_lib_prefix(aether-store)
