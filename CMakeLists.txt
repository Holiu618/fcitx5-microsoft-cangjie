cmake_minimum_required(VERSION 3.16)
project(fcitx5-microsoft-cangjie VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

add_compile_options(-Wall -Wextra)

include(GNUInstallDirs)

find_package(PkgConfig REQUIRED)
pkg_check_modules(CANBERRA REQUIRED IMPORTED_TARGET libcanberra)

add_subdirectory(src/core)

if(NOT MICROSOFT_CANGJIE_CORE_ONLY)
    find_package(ECM REQUIRED NO_MODULE)
    set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH} ${CMAKE_MODULE_PATH})
    find_package(Fcitx5Core REQUIRED)

    set(MICROSOFT_CANGJIE_DATA_DIR
        "${CMAKE_INSTALL_FULL_DATADIR}/fcitx5/microsoft-cangjie")

    add_subdirectory(src/addon)

    install(FILES data/cangjie3.txt DESTINATION "${CMAKE_INSTALL_DATADIR}/fcitx5/microsoft-cangjie")
    install(FILES data/microsoftcangjie-addon.conf
            RENAME microsoftcangjie.conf
            DESTINATION "${CMAKE_INSTALL_DATADIR}/fcitx5/addon")
    install(FILES data/microsoftcangjie-im.conf
            RENAME microsoftcangjie.conf
            DESTINATION "${CMAKE_INSTALL_DATADIR}/fcitx5/inputmethod")
endif()
