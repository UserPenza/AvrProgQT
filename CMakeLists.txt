cmake_minimum_required(VERSION 3.16)
project(AvrProgQT VERSION 1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(AVRPROGQT_SANITIZE "Build with AddressSanitizer + UndefinedBehaviorSanitizer" OFF)
option(AVRPROGQT_BUILD_TESTS "Build the test suite (Qt Test)" ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets Xml)
if(AVRPROGQT_BUILD_TESTS)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test)
endif()

if(AVRPROGQT_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -g)
    add_link_options(-fsanitize=address,undefined)
endif()

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

# --- Core library -------------------------------------------------------
add_library(avrprogqt_core STATIC
    src/core/Paths.h
    src/core/Paths.cpp
    src/core/Language.h
    src/core/Language.cpp
    src/core/Log.h
    src/core/Log.cpp
    src/core/PresetData.h
    src/core/Presets.h
    src/core/Presets.cpp
    src/core/Settings.h
    src/core/Settings.cpp
    src/core/AvrdudeConf.h
    src/core/AvrdudeConf.cpp
    src/core/Fuses.h
    src/core/Fuses.cpp
    src/core/FuseSafety.h
    src/core/FuseSafety.cpp
    src/core/FuseBitInfo.h
    src/core/FuseBitInfo.cpp
    src/core/FuseDecoder.h
    src/core/FuseDecoder.cpp
    src/core/CmdLine.h
    src/core/CmdLine.cpp
    src/core/AvrSize.h
    src/core/AvrSize.cpp
    src/core/AvrdudeRunner.h
    src/core/AvrdudeRunner.cpp
    src/core/Version.h
)
target_include_directories(avrprogqt_core PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_compile_definitions(avrprogqt_core PUBLIC
    AVRPROGQT_SOURCE_DATA_DIR="${CMAKE_SOURCE_DIR}/data")
target_link_libraries(avrprogqt_core PUBLIC Qt6::Widgets Qt6::Xml)

# --- UI library ---------------------------------------------------------
add_library(avrprogqt_ui STATIC
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/UsageBar.h
    src/ui/UsageBar.cpp
    src/ui/UiHelpers.h
    src/ui/UiHelpers.cpp
    src/ui/AboutDialog.h
    src/ui/AboutDialog.cpp
    src/ui/EnterTextDialog.h
    src/ui/EnterTextDialog.cpp
    src/ui/FuseSelectorDialog.h
    src/ui/FuseSelectorDialog.cpp
    src/ui/OptionsDialog.h
    src/ui/OptionsDialog.cpp
    src/ui/PresetManagerDialog.h
    src/ui/PresetManagerDialog.cpp
    src/ui/FuseSummaryDialog.h
    src/ui/FuseSummaryDialog.cpp
)
target_link_libraries(avrprogqt_ui PUBLIC avrprogqt_core Qt6::Widgets Qt6::Xml)

# --- Application --------------------------------------------------------
add_executable(AvrProgQT src/app/main.cpp)
target_link_libraries(AvrProgQT PRIVATE avrprogqt_ui)

# --- Install ------------------------------------------------------------
# cmake --install build --prefix ~/.local
#   bin/AvrProgQT
#   share/AvrProgQT/{Languages,bits.xml,presets.xml,icon.png}
#   share/applications/AvrProgQT.desktop
#   share/icons/hicolor/48x48/apps/avrprogqt.png
include(GNUInstallDirs)
# Keep RPATH to Qt outside default system paths (Qt Online Installer / non-standard prefix).
set_target_properties(AvrProgQT PROPERTIES INSTALL_RPATH_USE_LINK_PATH TRUE)
install(TARGETS AvrProgQT RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY data/ DESTINATION ${CMAKE_INSTALL_DATADIR}/AvrProgQT)
install(FILES packaging/AvrProgQT.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/icon.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/48x48/apps
        RENAME avrprogqt.png)
install(FILES LICENSE
        DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/AvrProgQT)

if(AVRPROGQT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
