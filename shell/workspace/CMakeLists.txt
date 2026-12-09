qt_add_executable(aether-wallpaper
    main.cpp
)

qt_add_qml_module(aether-wallpaper
    URI Aether.Wallpaper
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/Wallpaper"
    QML_FILES
        WallpaperWindow.qml
)

target_compile_definitions(aether-wallpaper PRIVATE
    AETHER_QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/qml"
)

target_link_libraries(aether-wallpaper PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    LayerShellQt::Interface
    aether_design_system
    aether_components
)

install(TARGETS aether-wallpaper RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

# Ship the QML module with the executable so that the installed binary is self-sufficient.
install(DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/Wallpaper"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/qml/Aether"
)

aether_alias_qml_plugin_with_lib_prefix(aether-wallpaper)
