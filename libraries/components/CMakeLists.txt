qt_add_qml_module(aether_components
    URI Aether.Components
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/Components"
    SOURCES
        AppIdentity.h
        AppIdentity.cpp
        AppLauncher.h
        AppLauncher.cpp
        DesktopAppModel.h
        DesktopAppModel.cpp
        DesktopItemsModel.h
        DesktopItemsModel.cpp
        GlassBlur.h
        GlassBlur.cpp
        PinnedAppMatch.h
        SystemEventMonitor.h
        SystemEventMonitor.cpp
        SystemTrayBackend.h
        SystemTrayBackend.cpp
        ThemeIconProvider.h
        TrayIconPixmap.h
        WindowScreen.h
    QML_FILES
        AetherButton.qml
        AetherCard.qml
        AetherConfirmDialog.qml
        AetherDialog.qml
        AetherGlassSurface.qml
        AetherIcon.qml
        AetherSwitch.qml
        AetherTextField.qml
)

# The shell's own glyph set, embedded: it does not depend on the icon theme of the machine.
qt_add_resources(aether_components "aether_shell_icons"
    PREFIX "/aether/icons"
    BASE "icons"
    FILES icons/appearance.svg icons/applications.svg icons/audio.svg icons/bluetooth.svg icons/calendar.svg
          icons/camera.svg icons/display.svg icons/dock.svg icons/keyboard.svg icons/layout.svg
          icons/network.svg icons/notifications.svg icons/settings.svg icons/store.svg icons/terminal.svg icons/user.svg
)


target_link_libraries(aether_components
    PRIVATE
        Qt6::Core
        Qt6::DBus
        Qt6::Gui
        Qt6::Quick
        Qt6::Qml
        KF6::WindowSystem
        aether_design_system
)

# The plugin is installed three levels deeper: <libdir>/qml/Aether/Components/.
set_target_properties(aether_componentsplugin PROPERTIES INSTALL_RPATH "$ORIGIN/../../..")

install(TARGETS aether_components aether_componentsplugin
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)
target_include_directories(aether_components PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
install(DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/Components"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/qml/Aether"
)

aether_alias_qml_plugin_with_lib_prefix(aether_components)
