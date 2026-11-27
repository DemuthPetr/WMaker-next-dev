cmake_minimum_required(VERSION 3.20)
project(wmaker-next-panel LANGUAGES C CXX)

# WMaker-Next panel: clock bar, desktop notifications and system tray for the wlmaker
# session. Uses wlr-layer-shell (LayerShellQt), so it docks to a screen edge
# and its popups never take keyboard focus.

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets DBus WaylandClient)
find_package(LayerShellQt REQUIRED)

add_executable(wmaker-next-panel
  main.cpp
  config.cpp
  identify.cpp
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

install(TARGETS wmaker-next-panel wmaker-next-outputs DESTINATION bin)
