cmake_minimum_required(VERSION 3.28)

project(AetherDesktop
    VERSION 0.1.0
    DESCRIPTION "Aether Desktop Environment for Fedora Linux"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

include(CTest)

find_package(ECM 6.0 NO_MODULE)
if(ECM_FOUND)
    list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
    include(KDEInstallDirs)
    include(KDECMakeSettings)
    include(KDECompilerSettings NO_POLICY_SCOPE)
else()
    include(GNUInstallDirs)
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Quick Qml DBus)
find_package(KF6 6.0 REQUIRED COMPONENTS WindowSystem Config)
find_package(LayerShellQt REQUIRED)
find_package(KWayland REQUIRED)
qt_standard_project_setup(REQUIRES 6.8)

# Where the QML modules are installed, relative to the prefix: lets each executable locate them
# from its own location at run time (see libraries/design-system/AetherQmlPaths.h).
add_compile_definitions(AETHER_INSTALL_LIBDIR="${CMAKE_INSTALL_LIBDIR}")

# Relative to each installed executable, so that the install tree works from any prefix (or moved)
# without relying on LD_LIBRARY_PATH. The QML plugins get their own depth below.
set(CMAKE_INSTALL_RPATH "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}")
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)

set(QML_IMPORT_PATH "${CMAKE_BINARY_DIR}/qml" CACHE STRING "QML import path for tooling" FORCE)

# Debian and Ubuntu load a QML plugin as lib<name>.so whatever its qmldir says (Qt's own modules are shipped that way),
# whereas Fedora, Arch Linux and openSUSE accept the bare name too. Give each plugin the second name, as a symlink,
# so that one build tree and one install tree work everywhere. Call it from the directory that defines the module.
function(aether_alias_qml_plugin_with_lib_prefix module)
    set(plugin "${module}plugin")
    if(NOT TARGET ${plugin})
        return()
    endif()
    add_custom_command(TARGET ${plugin} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E rm -f "$<TARGET_FILE_DIR:${plugin}>/lib$<TARGET_FILE_NAME:${plugin}>"
        COMMAND ${CMAKE_COMMAND} -E create_symlink "$<TARGET_FILE_NAME:${plugin}>"
                "$<TARGET_FILE_DIR:${plugin}>/lib$<TARGET_FILE_NAME:${plugin}>"
        COMMENT "Aliasing ${plugin} with the lib prefix expected by Debian and Ubuntu"
    )
endfunction()

# Modules M1 (Design System & Components)
add_subdirectory(libraries/design-system)
add_subdirectory(libraries/components)

# Modules M2 (Shell)
add_subdirectory(shell/panel)
add_subdirectory(shell/dock)
add_subdirectory(shell/launcher)
add_subdirectory(shell/control-panel)
add_subdirectory(shell/snap-layouts)
add_subdirectory(shell/workspace)

# Modules M6 (Applications natives)
add_subdirectory(apps/control-center)
add_subdirectory(apps/store)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()


message(STATUS "AetherDesktop ${PROJECT_VERSION} configured (Qt ${Qt6_VERSION})")
