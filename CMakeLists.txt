cmake_minimum_required(VERSION 3.21)

project(Songbook VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SONGBOOK_BUNDLE_ID "com.example.songbook" CACHE STRING "iOS bundle identifier / Android package name")

find_package(Qt6 6.12 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2)

qt_standard_project_setup(REQUIRES 6.12)

qt_add_library(songbookcore STATIC
    src/chordpro.cpp
    src/chordpro.h
    src/chordshape.cpp
    src/chordshape.h
    src/chordsheet.cpp
    src/chordsheet.h
    src/guitar.cpp
    src/guitar.h
    src/song.h
    src/songjson.cpp
    src/songjson.h
    src/songsearch.cpp
    src/songsearch.h
    src/ukulele.cpp
    src/ukulele.h
)
target_include_directories(songbookcore PUBLIC src)
target_link_libraries(songbookcore PUBLIC Qt6::Core)

add_subdirectory(app)

if(NOT ANDROID AND NOT IOS)
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()
endif()
