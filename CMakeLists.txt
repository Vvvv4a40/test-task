cmake_minimum_required(VERSION 3.21)

project(TouchstoneViewer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Widgets)

set(APP_SOURCES
    src/main.cpp
    src/measurement_controller.cpp
    src/measurement_controller.h
    src/touchstone_parser.cpp
    src/touchstone_parser.h
    resources.qrc
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_add_executable(touchstone_viewer ${APP_SOURCES})
else()
    add_executable(touchstone_viewer ${APP_SOURCES})
endif()

target_link_libraries(touchstone_viewer
    PRIVATE
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Gui
        Qt${QT_VERSION_MAJOR}::Qml
        Qt${QT_VERSION_MAJOR}::Quick
        Qt${QT_VERSION_MAJOR}::QuickControls2
        Qt${QT_VERSION_MAJOR}::Widgets
)

if(MSVC)
    target_compile_options(touchstone_viewer PRIVATE /utf-8)
endif()

install(TARGETS touchstone_viewer
    RUNTIME DESTINATION .
    BUNDLE DESTINATION .
    LIBRARY DESTINATION .
)

include(CTest)
if(BUILD_TESTING)
    add_executable(touchstone_parser_tests
        tests/parser_smoke.cpp
        src/touchstone_parser.cpp
    )
    target_include_directories(touchstone_parser_tests PRIVATE src)
    if(MSVC)
        target_compile_options(touchstone_parser_tests PRIVATE /utf-8)
    endif()
    add_test(NAME touchstone_parser_tests COMMAND touchstone_parser_tests)
endif()
