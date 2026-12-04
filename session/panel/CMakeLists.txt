cmake_minimum_required(VERSION 3.20)
project(wmaker-next-panel LANGUAGES C CXX)

# WMaker-Next panel: clock bar, desktop notifications and system tray for WMaker-Next
# session. Uses wlr-layer-shell (LayerShellQt), so it docks to a screen edge
# and its popups never take keyboard focus.

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets DBus WaylandClient)
find_package(LayerShellQt REQUIRED)
# LayerShellQt::Window::setScreen() is new in 6.4. Before, the layer surface
# takes the screen of its QWindow.
if(LayerShellQt_VERSION VERSION_GREATER_EQUAL 6.4)
  add_compile_definitions(WMN_LAYERSHELL_SET_SCREEN)
endif()

add_executable(wmaker-next-panel
  main.cpp
  config.cpp
  identify.cpp
  region.cpp
  bar.cpp
  appicons.cpp
  notifications.cpp
  plist.cpp
  sni.cpp
  toplevels.cpp
  tray.cpp)
# Taskbar: windows are listed through wlr-foreign-toplevel-management.
qt6_generate_wayland_protocol_client_sources(wmaker-next-panel
  FILES ${CMAKE_CURRENT_SOURCE_DIR}/protocols/wlr-foreign-toplevel-management-unstable-v1.xml)
# (Its C interface tables are generated as C: the project enables C.)
target_link_libraries(wmaker-next-panel PRIVATE
  Qt6::Widgets Qt6::DBus Qt6::WaylandClient LayerShellQt::Interface)

# Displays as JSON, for the settings tool: Modes and arrangement (wlr-output-management).
find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_CLIENT REQUIRED wayland-client)
find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)
set(OUTPUT_MGMT_XML ${CMAKE_CURRENT_SOURCE_DIR}/protocols/wlr-output-management-unstable-v1.xml)
add_custom_command(
  OUTPUT wlr-output-management-unstable-v1-client-protocol.h wlr-output-management-unstable-v1-protocol.c
  COMMAND ${WAYLAND_SCANNER} client-header ${OUTPUT_MGMT_XML} wlr-output-management-unstable-v1-client-protocol.h
  COMMAND ${WAYLAND_SCANNER} private-code ${OUTPUT_MGMT_XML} wlr-output-management-unstable-v1-protocol.c
  DEPENDS ${OUTPUT_MGMT_XML})
add_executable(wmaker-next-outputs outputs.c
  ${CMAKE_CURRENT_BINARY_DIR}/wlr-output-management-unstable-v1-protocol.c)
target_include_directories(wmaker-next-outputs PRIVATE ${CMAKE_CURRENT_BINARY_DIR} ${WAYLAND_CLIENT_INCLUDE_DIRS})
target_link_libraries(wmaker-next-outputs PRIVATE ${WAYLAND_CLIENT_LIBRARIES})

# Screenshots (wlr-screencopy, xdg-output), saved as PNG through cairo.
pkg_check_modules(CAIRO REQUIRED cairo)
set(SCREENCOPY_XML ${CMAKE_CURRENT_SOURCE_DIR}/protocols/wlr-screencopy-unstable-v1.xml)
set(XDG_OUTPUT_XML ${CMAKE_CURRENT_SOURCE_DIR}/protocols/xdg-output-unstable-v1.xml)
add_custom_command(
  OUTPUT wlr-screencopy-unstable-v1-client-protocol.h wlr-screencopy-unstable-v1-protocol.c
         xdg-output-unstable-v1-client-protocol.h xdg-output-unstable-v1-protocol.c
  COMMAND ${WAYLAND_SCANNER} client-header ${SCREENCOPY_XML} wlr-screencopy-unstable-v1-client-protocol.h
  COMMAND ${WAYLAND_SCANNER} private-code ${SCREENCOPY_XML} wlr-screencopy-unstable-v1-protocol.c
  COMMAND ${WAYLAND_SCANNER} client-header ${XDG_OUTPUT_XML} xdg-output-unstable-v1-client-protocol.h
  COMMAND ${WAYLAND_SCANNER} private-code ${XDG_OUTPUT_XML} xdg-output-unstable-v1-protocol.c
  DEPENDS ${SCREENCOPY_XML} ${XDG_OUTPUT_XML})
add_executable(wmaker-next-screenshot screenshot.c
  ${CMAKE_CURRENT_BINARY_DIR}/wlr-screencopy-unstable-v1-protocol.c
  ${CMAKE_CURRENT_BINARY_DIR}/xdg-output-unstable-v1-protocol.c)
target_include_directories(wmaker-next-screenshot PRIVATE ${CMAKE_CURRENT_BINARY_DIR}
  ${WAYLAND_CLIENT_INCLUDE_DIRS} ${CAIRO_INCLUDE_DIRS})
target_link_libraries(wmaker-next-screenshot PRIVATE ${WAYLAND_CLIENT_LIBRARIES} ${CAIRO_LIBRARIES} m)

install(TARGETS wmaker-next-panel wmaker-next-outputs wmaker-next-screenshot DESTINATION bin)
