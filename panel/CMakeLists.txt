cmake_minimum_required(VERSION 3.20)
project(wmaker-next-panel LANGUAGES CXX)

# WMaker-Next panel: clock bar and desktop notifications for the wlmaker
# session. Uses wlr-layer-shell (LayerShellQt), so it docks to a screen edge
# and its popups never take keyboard focus.

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets DBus)
find_package(LayerShellQt REQUIRED)

add_executable(wmaker-next-panel
  main.cpp
  config.cpp
  bar.cpp
  notifications.cpp)
target_link_libraries(wmaker-next-panel PRIVATE
  Qt6::Widgets Qt6::DBus LayerShellQt::Interface)

install(TARGETS wmaker-next-panel DESTINATION bin)
