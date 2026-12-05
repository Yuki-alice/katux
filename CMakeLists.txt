cmake_minimum_required(VERSION 3.21)

set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version")

project(katux VERSION 0.0.1 DESCRIPTION "Lightweight paper reader & Markdown notes" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Pdf PdfWidgets)
qt_standard_project_setup()

qt_add_executable(katux WIN32 MACOSX_BUNDLE
    src/app/main.cpp
    src/app/MainWindow.h
    src/app/MainWindow.cpp
    src/notes/MarkdownHighlighter.h
    src/notes/MarkdownHighlighter.cpp
)

target_include_directories(katux PRIVATE src)
target_compile_definitions(katux PRIVATE KATUX_VERSION="${PROJECT_VERSION}")
target_link_libraries(katux PRIVATE Qt6::Widgets Qt6::Pdf Qt6::PdfWidgets)

set_target_properties(katux PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.yuki-alice.katux"
    MACOSX_BUNDLE_BUNDLE_NAME "Katux"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
)

if(MSVC)
    target_compile_options(katux PRIVATE /W4 /utf-8)
else()
    target_compile_options(katux PRIVATE -Wall -Wextra)
endif()
