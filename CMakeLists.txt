# -----------------------------------------------------------------------------
#  smart_levers - X-Plane plugin (Dear ImGui via ImgWindow)
#
#  Layout:
#     CMakeLists.txt
#     src/app/             the plugin frame: entry points, main window, About, the pickup overlay
#     src/core/            shared by every part: fixed values, log, settings, ui, util, xp, the command list
#     src/levers/          Smart Levers: model/ (profiles), engine/ (axes, writers, events, shift), pages/
#     src/shifter/         Button Shifter (coming): model/, engine/, pages/
#     tools/               command-line test of the core (no X-Plane needed)
#     libs/xpsdk/          X-Plane SDK 4.x (unpack libs/XPSDK.zip here yourself)
#     libs/imgui/          Dear ImGui
#     libs/ImgWindow/      ImgWindow
#     libs/loguru/         loguru logging
#     libs/fmt/            {fmt} (include/ + src/)
#     libs/json/           nlohmann/json (include/nlohmann/json.hpp)
#     libs/fonts/          IconsFontAwesome5.h + fa-solid-900.inc
#   data/sl_manip_types.ini: shipped in the plugin folder (install, post-build copy, deploy)
#
#  Build (Linux, Windows, macOS - the same commands):
#     cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
#     cmake --build build --config Release -j
#  Result: <out>/smart_levers/<lin_x64|win_x64|mac_x64>/smart_levers.xpl
#          <out> = the build folder (Makefiles / Ninja), or build/<config> (Visual Studio / Xcode)
#  Install:  cmake --install build --prefix "<X-Plane>/Resources/plugins"
#  Test tool (SL_BUILD_TOOLS, ON by default): <out>/tools/sl_profile_test
# -----------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.20)

# macOS: one plugin file for Apple Silicon and Intel Macs.
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS: architectures in the plugin")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "macOS: oldest supported macOS version")

# Windows: link the C/C++ runtime into the plugin (/MT): no Visual C++ redistributable needed.
cmake_policy(SET CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# The project name is the plugin id (folder and .xpl name). It must stay the same as
# info::kPluginId in src/core/SharedInfo.h. The version is in src/core/SharedInfo.h, not here.
project(smart_levers
    DESCRIPTION "Smart Levers - X-Plane plugin"
    LANGUAGES C CXX)

if(WIN32)
    set(SL_PLATFORM_DIR "win_x64")
elseif(APPLE)
    set(SL_PLATFORM_DIR "mac_x64")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(SL_PLATFORM_DIR "lin_x64")
else()
    message(FATAL_ERROR "${PROJECT_NAME} builds on Linux, Windows and macOS only.")
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# --- Where the results go -------------------------------------------------------------
# Single-config generators (Makefiles, Ninja): straight inside the build folder.
# Multi-config (Visual Studio, Xcode): a subfolder per type (build/Debug/...).
get_property(_sl_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(_sl_multi_config)
    set(SL_OUT_DIR "${CMAKE_BINARY_DIR}/$<CONFIG>")
else()
    set(SL_OUT_DIR "${CMAKE_BINARY_DIR}")
endif()
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${SL_OUT_DIR}/lib")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)       # everything ends up in a shared object
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

option(SL_BUILD_TOOLS "Also build the command-line test tool (tools/)" ON)
option(SL_BUILD_PLUGIN "Build the plugin (OFF: only the core and the test tool, no OpenGL needed)" ON)

# --- Paths ------------------------------------------------------------------------
set(SL_LIBS_DIR    "${CMAKE_CURRENT_SOURCE_DIR}/libs"  CACHE PATH "Third-party libraries root")
set(IMGUI_DIR      "${SL_LIBS_DIR}/imgui"              CACHE PATH "Dear ImGui root")
set(IMGWINDOW_DIR  "${SL_LIBS_DIR}/ImgWindow"          CACHE PATH "ImgWindow root")
set(LOGURU_DIR     "${SL_LIBS_DIR}/loguru"             CACHE PATH "loguru root")
set(FMT_DIR        "${SL_LIBS_DIR}/fmt"                CACHE PATH "{fmt} root (include/ and src/)")
set(JSON_DIR       "${SL_LIBS_DIR}/json"               CACHE PATH "nlohmann/json root (include/)")
set(FONTS_DIR      "${SL_LIBS_DIR}/fonts"              CACHE PATH "Embedded fonts")

foreach(_check
        "${FMT_DIR}/include/fmt/format.h"
        "${FMT_DIR}/src/format.cc"
        "${JSON_DIR}/include/nlohmann/json.hpp"
        "${LOGURU_DIR}/loguru.cpp")
    if(NOT EXISTS "${_check}")
        message(FATAL_ERROR "Missing dependency: ${_check}")
    endif()
endforeach()

# --- {fmt} (static) -----------------------------------------------------------------
add_library(sl_fmt STATIC "${FMT_DIR}/src/format.cc" "${FMT_DIR}/src/os.cc")
target_include_directories(sl_fmt SYSTEM PUBLIC "${FMT_DIR}/include")
target_compile_options(sl_fmt PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/w /utf-8,-w>)
if(MSVC)
    target_compile_options(sl_fmt PUBLIC /utf-8)              # {fmt} requires UTF-8 sources on MSVC
endif()

# --- nlohmann/json (header only) -------------------------------------------------------
add_library(sl_json INTERFACE)
target_include_directories(sl_json SYSTEM INTERFACE "${JSON_DIR}/include")

# --- loguru (static) -------------------------------------------------------------
add_library(loguru STATIC "${LOGURU_DIR}/loguru.cpp")
target_include_directories(loguru SYSTEM PUBLIC "${LOGURU_DIR}")
target_compile_definitions(loguru PUBLIC LOGURU_WITH_STREAMS=0 LOGURU_USE_FMTLIB=0)
target_compile_options(loguru PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/w,-w>)
find_package(Threads REQUIRED)
target_link_libraries(loguru PUBLIC Threads::Threads ${CMAKE_DL_LIBS})

# --- The core: no X-Plane, shared by the plugin and the test tool ------------------------
set(SL_CORE_SOURCES
    src/core/Globals.cpp
    src/core/Globals.h
    src/core/SharedInfo.h
    src/core/util/Utils.cpp
    src/core/util/Utils.h
    src/core/util/Libraries.cpp
    src/core/util/Libraries.h
    src/core/log/Log.cpp
    src/core/log/Log.h
    src/core/settings/Settings.cpp
    src/core/settings/Settings.h
    src/levers/model/Profile.cpp
    src/levers/model/Profile.h
    src/levers/model/ProfileStore.cpp
    src/levers/model/ProfileStore.h
    src/levers/model/ProfileSet.cpp
    src/levers/model/ProfileSet.h
    src/levers/engine/LeverMath.cpp
    src/levers/engine/LeverMath.h
    src/core/shift/Shift.cpp
    src/core/shift/Shift.h
    src/core/commands/CommandList.cpp
    src/core/commands/CommandList.h
    src/core/commands/Lookup.cpp
    src/shifter/engine/ControlFill.cpp
    src/shifter/engine/ControlFill.h
    src/core/commands/Lookup.h
    src/core/aircraft/StopThread.h
    src/core/aircraft/ManipTypes.cpp
    src/core/aircraft/ManipTypes.h
    src/core/aircraft/ObjScan.cpp
    src/core/aircraft/ObjScan.h
    src/core/aircraft/Scanner.cpp
    src/core/aircraft/Scanner.h
    src/core/aircraft/CockpitCache.cpp
    src/core/aircraft/CockpitCache.h
    src/core/aircraft/Cockpit.cpp
    src/core/aircraft/Cockpit.h
    src/shifter/model/ButtonProfile.cpp
    src/shifter/model/ButtonProfile.h
    src/shifter/model/ButtonProfileSet.cpp
    src/shifter/model/ButtonProfileSet.h
    src/shifter/model/ButtonStore.cpp
    src/shifter/model/ButtonStore.h
    src/shifter/engine/ActionLogic.cpp
    src/shifter/engine/ActionLogic.h
    src/levers/engine/EventLogic.cpp
    src/levers/engine/EventLogic.h)
add_library(sl_core STATIC ${SL_CORE_SOURCES})
target_include_directories(sl_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(sl_core PUBLIC sl_fmt loguru PRIVATE sl_json)
if(MSVC)
    # /Zc:preprocessor: the standard preprocessor (the LOG_* macros use __VA_OPT__), so PUBLIC.
    target_compile_options(sl_core PRIVATE /W4 /permissive- /Zc:__cplusplus PUBLIC /Zc:preprocessor)
    target_compile_definitions(sl_core PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(sl_core PRIVATE -Wall -Wextra -Wshadow)
endif()

if(SL_BUILD_TOOLS)
    add_executable(sl_profile_test tools/sl_profile_test.cpp)
    target_link_libraries(sl_profile_test PRIVATE sl_core)
    if(NOT MSVC)
        target_compile_options(sl_profile_test PRIVATE -Wall -Wextra -Wshadow)
    endif()
    set_target_properties(sl_profile_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${SL_OUT_DIR}/tools")
    # The test reads the shipped switch types file from the repository.
    target_compile_definitions(sl_profile_test PRIVATE SL_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
endif()

if(NOT SL_BUILD_PLUGIN)
    return()
endif()

# --- X-Plane SDK ---------------------------------------------------------------------
# Expected unpacked in libs/xpsdk/ (CHeaders/, Libraries/), or pass -DXPSDK_DIR=<folder>.
set(XPSDK_DIR "${SL_LIBS_DIR}/xpsdk" CACHE PATH "X-Plane SDK folder (holds CHeaders/ and Libraries/)")
message(STATUS "${PROJECT_NAME}: X-Plane SDK ${XPSDK_DIR}")
if(NOT EXISTS "${XPSDK_DIR}/CHeaders/XPLM/XPLMDefs.h")
    message(FATAL_ERROR "No X-Plane SDK in ${XPSDK_DIR} (CHeaders/XPLM/XPLMDefs.h is missing). "
                        "Unpack libs/XPSDK.zip so that its SDK/ folder becomes libs/xpsdk, or pass -DXPSDK_DIR=<folder>.")
endif()

foreach(_check
        "${IMGUI_DIR}/imgui.h"
        "${IMGWINDOW_DIR}/ImgWindow.h"
        "${FONTS_DIR}/IconsFontAwesome5.h"
        "${FONTS_DIR}/fa-solid-900.inc")
    if(NOT EXISTS "${_check}")
        message(FATAL_ERROR "Missing dependency: ${_check}")
    endif()
endforeach()

add_library(xpsdk INTERFACE)
target_include_directories(xpsdk SYSTEM INTERFACE
    "${XPSDK_DIR}/CHeaders/XPLM"
    "${XPSDK_DIR}/CHeaders/Widgets")
# API levels: up to XPLM400 (X-Plane 12: the list of every dataref that exists, for the lookup list).
# Do NOT add XPLM440: ImgWindow's Panel Graphics bridge relies on it being undefined.
target_compile_definitions(xpsdk INTERFACE
    XPLM200=1 XPLM210=1 XPLM300=1 XPLM301=1 XPLM303=1 XPLM400=1
    APL=$<BOOL:${APPLE}> IBM=$<BOOL:${WIN32}> LIN=$<STREQUAL:${SL_PLATFORM_DIR},lin_x64>)
if(WIN32)
    set(_sl_xplm_lib "${XPSDK_DIR}/Libraries/Win/XPLM_64.lib")
    if(NOT EXISTS "${_sl_xplm_lib}")
        message(FATAL_ERROR "Missing ${_sl_xplm_lib} (is it in the SDK zip?)")
    endif()
    target_link_libraries(xpsdk INTERFACE "${_sl_xplm_lib}")
elseif(APPLE)
    # Linked by its binary, so a zip that stored the framework's symlinks as files still works.
    file(GLOB _sl_xplm_bins "${XPSDK_DIR}/Libraries/Mac/XPLM.framework/Versions/*/XPLM")
    set(_sl_xplm_lib "")
    foreach(_bin IN LISTS _sl_xplm_bins)
        if(NOT IS_SYMLINK "${_bin}" AND NOT IS_DIRECTORY "${_bin}")
            file(SIZE "${_bin}" _size)
            if(_size GREATER 1000)
                set(_sl_xplm_lib "${_bin}")
            endif()
        endif()
    endforeach()
    if(NOT _sl_xplm_lib)
        message(FATAL_ERROR "No XPLM framework binary under ${XPSDK_DIR}/Libraries/Mac")
    endif()
    target_link_libraries(xpsdk INTERFACE "${_sl_xplm_lib}")
endif()
# Linux: XPLM symbols stay undefined; X-Plane resolves them when it loads the plugin.

# --- OpenGL (provided by the system / GPU driver) ---------------------------------------
if(SL_PLATFORM_DIR STREQUAL "lin_x64")
    set(OpenGL_GL_PREFERENCE GLVND)
endif()
find_package(OpenGL REQUIRED)                  # Ubuntu/Debian: apt install libgl-dev

if(MSVC)
    add_compile_options(/utf-8 /MP)
    add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
endif()
if(APPLE)
    add_compile_definitions(GL_SILENCE_DEPRECATION)
endif()

# --- Dear ImGui (static) ------------------------------------------------------------
add_library(imgui STATIC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/misc/cpp/imgui_stdlib.cpp")
target_include_directories(imgui SYSTEM PUBLIC "${IMGUI_DIR}" "${IMGUI_DIR}/misc/cpp")
if(APPLE)
    # Copy to the macOS clipboard: ImGui's own macOS clipboard code.
    target_compile_definitions(imgui PUBLIC IMGUI_ENABLE_OSX_DEFAULT_CLIPBOARD_FUNCTIONS)
    target_link_libraries(imgui PUBLIC "-framework ApplicationServices")
endif()

# --- ImgWindow (static) -----------------------------------------------------------
add_library(imgwindow STATIC "${IMGWINDOW_DIR}/ImgWindow.cpp" "${IMGWINDOW_DIR}/ImgFontAtlas.cpp")
target_include_directories(imgwindow SYSTEM PUBLIC "${IMGWINDOW_DIR}")
target_compile_definitions(imgwindow PUBLIC IMGWINDOW_USE_PANEL_GRAPHICS)
target_link_libraries(imgwindow PUBLIC imgui xpsdk OpenGL::GL)
if(APPLE)
    target_link_libraries(imgwindow PUBLIC "-framework CoreGraphics")
endif()
if(WIN32)
    # The SDK has GL/gl.h but no GL/glext.h, which ImgWindow includes: libs/GL supplies it.
    set(SL_GLEXT_DIR "${SL_LIBS_DIR}" CACHE PATH "Windows: folder that holds GL/glext.h")
    target_include_directories(imgwindow SYSTEM PUBLIC "${SL_GLEXT_DIR}" "${SL_GLEXT_DIR}/GL")
endif()

add_library(fonts INTERFACE)
target_include_directories(fonts SYSTEM INTERFACE "${FONTS_DIR}")

# --- Plugin -------------------------------------------------------------------------
add_library(${PROJECT_NAME} MODULE
    # The plugin frame: entry points, the main window, what the pages share
    src/app/smart_levers.cpp
    src/app/PluginWindow.cpp
    src/app/PluginWindow.h
    src/app/PageContext.h
    # Screens: one folder each
    src/levers/pages/profiles/ProfilesPage.cpp
    src/levers/pages/profiles/ProfilesPage.h
    src/levers/pages/levers/LeversPage.cpp
    src/levers/pages/levers/LeversPage.h
    src/levers/pages/mappings/MappingsPage.cpp
    src/levers/pages/mappings/MappingsPage.h
    src/levers/pages/live/LivePage.cpp
    src/levers/pages/live/LivePage.h
    src/levers/pages/events/EventsPage.cpp
    src/levers/pages/events/EventsPage.h
    src/app/overlay/PickupOverlay.cpp
    src/app/overlay/PickupOverlay.h
    src/app/about/AboutPopup.cpp
    src/app/about/AboutPopup.h
    src/app/home/HomePage.cpp
    src/app/home/HomePage.h
    src/shifter/pages/ButtonProfilesPage.cpp
    src/shifter/pages/ButtonProfilesPage.h
    src/shifter/pages/ButtonSetsPage.cpp
    src/shifter/pages/ButtonSetsPage.h
    src/shifter/pages/ButtonTestPage.cpp
    src/shifter/pages/ButtonTestPage.h
    src/core/commands/NameTree.cpp
    src/core/commands/NameTree.h
    src/core/commands/NameFinder.cpp
    src/core/commands/NameFinder.h
    src/core/commands/XPlaneLists.cpp
    src/core/commands/XPlaneLists.h
    # Shared by several screens (the rest of shared/ is in sl_core)
    src/levers/engine/Axes.cpp
    src/levers/engine/Axes.h
    src/levers/engine/EventRunner.cpp
    src/shifter/engine/ButtonRunner.cpp
    src/shifter/engine/ButtonRunner.h
    src/levers/engine/EventRunner.h
    src/levers/engine/HandleWriter.cpp
    src/levers/engine/HandleWriter.h
    src/levers/engine/ThrottleWriter.cpp
    src/levers/engine/ThrottleWriter.h
    src/levers/engine/WriterStatus.h
    src/core/ui/Fonts.cpp
    src/core/ui/Fonts.h
    src/core/ui/Theme.h
    src/core/ui/Widgets.cpp
    src/core/ui/Widgets.h
    src/core/ui/Steps.cpp
    src/core/ui/Steps.h
    src/core/ui/Clipboard.cpp
    src/core/ui/Clipboard.h
    src/core/ui/Links.cpp
    src/core/ui/Links.h
    src/core/xp/XPlane.cpp
    src/core/xp/XPlane.h)
target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
# ImGee (in ImgWindow's contrib/): header-only parts, e.g. extensions/TimedTooltip/imgui_tooltip_ext.h.
target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE "${IMGWINDOW_DIR}/contrib/ImGee")
if(MSVC)
    # /Zc:preprocessor: the standard preprocessor (the LOG_* macros use __VA_OPT__).
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /permissive- /Zc:preprocessor /Zc:__cplusplus)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wshadow)
endif()
target_link_libraries(${PROJECT_NAME} PRIVATE sl_core imgwindow fonts)
if(WIN32)
    # Links.cpp: ShellExecute (the Donate button opens the browser).
    target_link_libraries(${PROJECT_NAME} PRIVATE shell32)
endif()

if(SL_PLATFORM_DIR STREQUAL "lin_x64")
    # Static C++ runtime; export only the five X-Plane entry points.
    set(SL_EXPORTS "${CMAKE_CURRENT_SOURCE_DIR}/src/app/smart_levers.sym")
    set_property(TARGET ${PROJECT_NAME} APPEND PROPERTY LINK_DEPENDS "${SL_EXPORTS}")
    target_link_options(${PROJECT_NAME} PRIVATE
        -static-libgcc -static-libstdc++ -Wl,--exclude-libs,ALL "-Wl,--version-script=${SL_EXPORTS}"
        -Wl,-O1 -Wl,--as-needed)
elseif(APPLE)
    target_link_options(${PROJECT_NAME} PRIVATE -Wl,-dead_strip)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
    PREFIX ""
    SUFFIX ".xpl"
    OUTPUT_NAME "${PROJECT_NAME}"
    LIBRARY_OUTPUT_DIRECTORY "${SL_OUT_DIR}/${PROJECT_NAME}/${SL_PLATFORM_DIR}")
install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION "${PROJECT_NAME}/${SL_PLATFORM_DIR}")

# --- Data files shipped in the plugin folder (next to the platform folders) -----------
# data/sl_manip_types.ini: the cockpit switch types the lookup lists read (from Shared Cockpit's).
set(SL_DATA_FILES "${CMAKE_CURRENT_SOURCE_DIR}/data/sl_manip_types.ini")
install(FILES ${SL_DATA_FILES} DESTINATION "${PROJECT_NAME}")
foreach(_sl_data IN LISTS SL_DATA_FILES)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_sl_data}" "${SL_OUT_DIR}/${PROJECT_NAME}/"
        VERBATIM)
endforeach()

# --- Deploy into local X-Plane installations (after every build) --------------------
# Copies the plugin to <XP root>/Resources/plugins/smart_levers/ for each root in
# SL_DEPLOY_XP_ROOTS that exists. -DSL_DEPLOY=OFF to disable. The profiles folder and
# smart_levers.ini there are never touched.
option(SL_DEPLOY "Copy the plugin into local X-Plane installations after each build" ON)
if(WIN32)
    set(SL_DEPLOY_HOME "C:" CACHE PATH "Folder that holds the X-Plane installations (C: = C:/xp12)")
else()
    set(SL_DEPLOY_HOME "$ENV{HOME}" CACHE PATH "Folder that holds the X-Plane installations")
endif()
string(REGEX REPLACE "[/\\]+$" "" _sl_home "${SL_DEPLOY_HOME}")    # no trailing slash: avoids C://xp12

if(WIN32)
    set(SL_DEPLOY_XP_ROOTS
        "${_sl_home}/xp12"
        CACHE STRING "X-Plane root folders to deploy the plugin into (; separated)")
else()
    set(SL_DEPLOY_XP_ROOTS
        "${_sl_home}/xp12" "${_sl_home}/xp12d" "${_sl_home}/xp12b" "${_sl_home}/xp12steam"
        CACHE STRING "X-Plane root folders to deploy the plugin into (; separated)")
endif()

if(SL_DEPLOY)
    set(_sl_deploy_script "${CMAKE_BINARY_DIR}/deploy_plugin.cmake")
    file(WRITE "${_sl_deploy_script}" [=[
string(REPLACE "|" ";" XP_ROOTS "${XP_ROOTS}")
get_filename_component(_name "${PLUGIN_FILE}" NAME)
foreach(_root IN LISTS XP_ROOTS)
    set(_plugins "${_root}/Resources/plugins")
    if(IS_DIRECTORY "${_plugins}")
        set(_dest "${_plugins}/${PLUGIN_NAME}/${PLATFORM_DIR}")
        file(MAKE_DIRECTORY "${_dest}")
        configure_file("${PLUGIN_FILE}" "${_dest}/${_name}.tmp" COPYONLY)
        file(RENAME "${_dest}/${_name}.tmp" "${_dest}/${_name}")
        string(REPLACE "|" ";" _data "${DATA_FILES}")
        foreach(_file IN LISTS _data)
            file(COPY "${_file}" DESTINATION "${_plugins}/${PLUGIN_NAME}")   # e.g. sl_manip_types.ini
        endforeach()
        message(STATUS "${PLUGIN_NAME}: deployed to ${_dest}")
    endif()
endforeach()
]=])
    string(REPLACE ";" "|" _sl_roots_arg "${SL_DEPLOY_XP_ROOTS}")
    string(REPLACE ";" "|" _sl_data_arg "${SL_DATA_FILES}")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND "${CMAKE_COMMAND}"
            "-DXP_ROOTS=${_sl_roots_arg}"
            "-DPLUGIN_FILE=$<TARGET_FILE:${PROJECT_NAME}>"
            "-DPLUGIN_NAME=${PROJECT_NAME}"
            "-DPLATFORM_DIR=${SL_PLATFORM_DIR}"
            "-DDATA_FILES=${_sl_data_arg}"
            -P "${_sl_deploy_script}"
        COMMENT "Deploying ${PROJECT_NAME} to local X-Plane installations"
        VERBATIM)
endif()
