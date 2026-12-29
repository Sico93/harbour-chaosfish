# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.10)
project(harbour-chaosfish VERSION 0.14.0 LANGUAGES CXX)

# Gerät: Qt 5.6 (Sailfish OS 5.1). Keine APIs neuer als Qt 5.6 verwenden.
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

option(CHAOSFISH_BUILD_APP "Sailfish-App bauen (braucht sailfishapp)" ON)
option(BUILD_TESTING "Unit-Tests der Kernlogik bauen" OFF)

find_package(Qt5 COMPONENTS Core Sql REQUIRED)

# Kernlogik ohne Oberfläche und ohne Netzwerk: testbar auf jedem Rechner mit Qt 5.
add_library(chaosfish-core STATIC
    src/core/schedule.cpp
    src/core/scheduleparser.cpp
    src/core/recordingstatus.cpp
    src/core/schedulemodel.cpp
    src/core/voctowebparser.cpp
    src/core/livestreams.cpp
    src/core/livestreammodel.cpp
    src/core/notices.cpp
    src/core/progress.cpp
    src/core/languages.cpp
    src/core/recordinglistmodel.cpp
    src/core/exchange.cpp
    src/core/richtext.cpp
)
target_include_directories(chaosfish-core PUBLIC src/core)
target_link_libraries(chaosfish-core PUBLIC Qt5::Core)

# Speicherung in SQLite (Qt5::Sql ist für Harbour erlaubt), ebenfalls ohne Oberfläche testbar.
add_library(chaosfish-data STATIC
    src/data/bookmarkstore.cpp
)
target_include_directories(chaosfish-data PUBLIC src/data)
target_link_libraries(chaosfish-data PUBLIC chaosfish-core Qt5::Core Qt5::Sql)

if(CHAOSFISH_BUILD_APP)
    find_package(Qt5 COMPONENTS Gui Network Qml Quick REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_search_module(SAILFISH REQUIRED IMPORTED_TARGET sailfishapp)
    # Im CI-Build (sb2) kam SAILFISH_INCLUDE_DIRS nicht an; Header deshalb zusätzlich direkt suchen.
    find_path(SAILFISHAPP_INCLUDE_DIR sailfishapp.h
        HINTS ${SAILFISH_INCLUDE_DIRS} ${SAILFISH_INCLUDEDIR}
        PATH_SUFFIXES sailfishapp)
    message(STATUS "sailfishapp ${SAILFISH_VERSION}: include_dirs='${SAILFISH_INCLUDE_DIRS}' "
                   "cflags='${SAILFISH_CFLAGS}' header='${SAILFISHAPP_INCLUDE_DIR}'")
    if(NOT SAILFISHAPP_INCLUDE_DIR)
        message(FATAL_ERROR "sailfishapp.h nicht gefunden")
    endif()

    add_executable(harbour-chaosfish
        src/app/main.cpp
        src/app/backupservice.cpp
        src/app/cacheddownload.cpp
        src/app/clock.h
        src/app/uisettings.h
        src/app/listselection.h
        src/app/nowplaying.h
        src/app/livestreamrepository.cpp
        src/app/recordingrepository.cpp
        src/app/reminderservice.cpp
        src/app/schedulerepository.cpp
    )
    target_compile_definitions(harbour-chaosfish PRIVATE
        $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:QT_QML_DEBUG>
        APP_VERSION="${PROJECT_VERSION}")
    target_include_directories(harbour-chaosfish PRIVATE ${SAILFISHAPP_INCLUDE_DIR})
    target_link_libraries(harbour-chaosfish
        chaosfish-core chaosfish-data Qt5::Gui Qt5::Network Qt5::Qml Qt5::Quick PkgConfig::SAILFISH)

    install(TARGETS harbour-chaosfish RUNTIME DESTINATION bin)
    install(DIRECTORY qml DESTINATION share/harbour-chaosfish)
    install(FILES data/conferences.json DESTINATION share/harbour-chaosfish)
    install(FILES harbour-chaosfish.desktop DESTINATION share/applications)
    foreach(size 86 108 128 172)
        install(FILES icons/${size}x${size}/harbour-chaosfish.png
                DESTINATION share/icons/hicolor/${size}x${size}/apps)
    endforeach()
endif()

if(BUILD_TESTING)
    enable_testing()
    find_package(Qt5 COMPONENTS Test REQUIRED)
    add_executable(tst_core tests/core/tst_core.cpp)
    target_link_libraries(tst_core chaosfish-core Qt5::Test)
    target_compile_definitions(tst_core PRIVATE FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/core")
    add_test(NAME tst_core COMMAND tst_core)
    add_executable(tst_data tests/storage/tst_bookmarkstore.cpp)
    target_link_libraries(tst_data chaosfish-data Qt5::Test)
    add_test(NAME tst_data COMMAND tst_data)
endif()
