cmake_minimum_required(VERSION 3.19)

project(
    fooyin-plugin-hatchedspectrum
    VERSION 0.1.1
    DESCRIPTION "foobar2000-style \"Hatched bars\" spectrum visualiser for fooyin: a crisp dot grid with a log frequency axis."
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Fooyin REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

create_fooyin_plugin(
    hatchedspectrum
    JSON_IN src/hatchedspectrum.json.in
    DEPENDS Fooyin::Core Fooyin::Gui Fooyin::Utils Qt6::Widgets
    SOURCES
        src/hatchedconfigdialog.cpp
        src/hatchedconfigdialog.h
        src/hatchedrenderer.cpp
        src/hatchedrenderer.h
        src/hatchedsettings.h
        src/hatchedspectrumplugin.cpp
        src/hatchedspectrumplugin.h
        src/hatchedspectrumwidget.cpp
        src/hatchedspectrumwidget.h
)

if(COMMAND create_fooyin_plugin_bundle)
    create_fooyin_plugin_bundle(hatchedspectrum NAME fooyin-plugin-hatchedspectrum FILES README.md)
endif()

# Offscreen render test: draws one frame from a synthetic signal to a PNG.
# Uses only the renderer, so it doesn't need a running fooyin.
option(HATCHED_BUILD_RENDER_TEST "Build the offscreen render test" OFF)
if(HATCHED_BUILD_RENDER_TEST)
    add_executable(hatched_render_test tests/render_test.cpp src/hatchedrenderer.cpp)
    target_include_directories(hatched_render_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(hatched_render_test PRIVATE Qt6::Gui)
endif()
