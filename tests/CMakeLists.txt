qt_add_executable(aether-gallery
    gallery/main.cpp
)

qt_add_qml_module(aether-gallery
    URI Aether.Gallery
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Aether/Gallery"
    QML_FILES
        gallery/Main.qml
)

target_compile_definitions(aether-gallery PRIVATE
    AETHER_QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/qml"
)

target_link_libraries(aether-gallery PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    aether_design_system
    aether_components
)

# --- Unit Test (Qt Quick Test) ---
find_package(Qt6 COMPONENTS QuickTest QUIET)
if(Qt6QuickTest_FOUND)
    add_executable(tst_design_system
        tst_design_system.cpp
    )
    target_compile_definitions(tst_design_system PRIVATE
        QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        AETHER_QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/qml"
    )
    target_link_libraries(tst_design_system PRIVATE
        Qt6::QuickTest
        Qt6::Qml
        aether_design_system
        aether_components
    )
    add_test(
        NAME tst_design_system
        COMMAND tst_design_system -platform offscreen
    )
endif()

find_package(Qt6 COMPONENTS Test QUIET)
if(Qt6Test_FOUND)
    add_executable(tst_shell_controllers
        tst_shell_controllers.cpp
        ${CMAKE_SOURCE_DIR}/libraries/design-system/AetherSettings.h
        ${CMAKE_SOURCE_DIR}/libraries/design-system/AetherSettings.cpp
        ${CMAKE_SOURCE_DIR}/libraries/components/AppLauncher.h
        ${CMAKE_SOURCE_DIR}/libraries/components/AppLauncher.cpp
        ${CMAKE_SOURCE_DIR}/libraries/components/DesktopAppModel.h
        ${CMAKE_SOURCE_DIR}/libraries/components/DesktopAppModel.cpp
        ${CMAKE_SOURCE_DIR}/shell/dock/DockController.h
        ${CMAKE_SOURCE_DIR}/shell/dock/DockController.cpp
        ${CMAKE_SOURCE_DIR}/shell/snap-layouts/SnapController.h
        ${CMAKE_SOURCE_DIR}/shell/snap-layouts/SnapController.cpp
        ${CMAKE_SOURCE_DIR}/apps/store/StoreBackend.h
        ${CMAKE_SOURCE_DIR}/apps/store/StoreBackend.cpp
    )
    target_include_directories(tst_shell_controllers PRIVATE
        ${CMAKE_SOURCE_DIR}/libraries/design-system
        ${CMAKE_SOURCE_DIR}/libraries/components
        ${CMAKE_SOURCE_DIR}/shell/dock
        ${CMAKE_SOURCE_DIR}/shell/snap-layouts
        ${CMAKE_SOURCE_DIR}/apps/store
    )
    target_link_libraries(tst_shell_controllers PRIVATE
        Qt6::Test
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::DBus
        LayerShellQt::Interface
    )
    add_test(
        NAME tst_shell_controllers
        COMMAND tst_shell_controllers -platform offscreen
    )

    add_executable(tst_components
        tst_components.cpp
        ${CMAKE_SOURCE_DIR}/libraries/components/AppIdentity.h
        ${CMAKE_SOURCE_DIR}/libraries/components/AppIdentity.cpp
        ${CMAKE_SOURCE_DIR}/libraries/components/DesktopAppModel.h
        ${CMAKE_SOURCE_DIR}/libraries/components/DesktopAppModel.cpp
        ${CMAKE_SOURCE_DIR}/libraries/components/DesktopItemsModel.h
        ${CMAKE_SOURCE_DIR}/libraries/components/DesktopItemsModel.cpp
        ${CMAKE_SOURCE_DIR}/libraries/components/SystemEventMonitor.h
        ${CMAKE_SOURCE_DIR}/libraries/components/SystemEventMonitor.cpp
        ${CMAKE_SOURCE_DIR}/libraries/components/SystemTrayBackend.h
        ${CMAKE_SOURCE_DIR}/libraries/components/SystemTrayBackend.cpp
    )
    target_include_directories(tst_components PRIVATE
        ${CMAKE_SOURCE_DIR}/libraries/components
    )
    target_link_libraries(tst_components PRIVATE
        Qt6::Test
        Qt6::Gui
        Qt6::Qml
        Qt6::DBus
    )
    add_test(
        NAME tst_components
        COMMAND tst_components
    )
endif()

aether_alias_qml_plugin_with_lib_prefix(aether-gallery)
