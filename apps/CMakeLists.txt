# Copyright (c) 2026 Philipp Kaeser (kaeser@gubbe.ch)
# Copyright 2023 Google LLC
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# https://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
cmake_minimum_required(VERSION 3.13)
add_subdirectory(libwlclient)
add_subdirectory(primitives)
add_library(wlm_graph_shared STATIC wlm_graph_shared.c)
target_include_directories(wlm_graph_shared PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(
  wlm_graph_shared
  libwlclient
  primitives)
add_executable(
  example_toplevel
  example_toplevel.c)
target_include_directories(example_toplevel PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(
  example_toplevel
  m
  libwlclient)
add_executable(
  neowmclock
  neowmclock.c)
target_include_directories(neowmclock PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(
  neowmclock
  libwlclient
  primitives
  m)
add_executable(
  neowmeyes
  neowmeyes.c)
target_include_directories(neowmeyes PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(
  neowmeyes
  m
  libwlclient)
add_executable(
  neowmcpugraph
  neowmcpugraph.c)
target_include_directories(neowmcpugraph PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(
  neowmcpugraph
  wlm_graph_shared
  libwlclient
  primitives)
add_executable(
  neowmmemgraph
  neowmmemgraph.c)
target_include_directories(neowmmemgraph PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(
  neowmmemgraph
  wlm_graph_shared
  libwlclient
  primitives)
add_executable(
  neowmnetgraph
  neowmnetgraph.c)
target_include_directories(neowmnetgraph PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(
  neowmnetgraph
  wlm_graph_shared
  libwlclient
  primitives)
add_executable(
  neowmbattery
  neowmbattery.c)
target_include_directories(neowmbattery PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(
  neowmbattery
  libbase
  libwlclient
  primitives)
install(
  TARGETS neowmclock neowmeyes neowmcpugraph neowmmemgraph neowmnetgraph neowmbattery
  DESTINATION "${CMAKE_INSTALL_BINDIR}")
if(iwyu_path_and_options)
  set_target_properties(
    wlm_graph_shared PROPERTIES
    C_INCLUDE_WHAT_YOU_USE "${iwyu_path_and_options}")
  set_target_properties(
    example_toplevel PROPERTIES
    C_INCLUDE_WHAT_YOU_USE "${iwyu_path_and_options}")
  set_target_properties(
    neowmclock PROPERTIES
    C_INCLUDE_WHAT_YOU_USE "${iwyu_path_and_options}")
  set_target_properties(
    neowmeyes PROPERTIES
    C_INCLUDE_WHAT_YOU_USE "${iwyu_path_and_options}")
  set_target_properties(
    neowmcpugraph PROPERTIES
    C_INCLUDE_WHAT_YOU_USE "${iwyu_path_and_options}")
  set_target_properties(
    neowmmemgraph PROPERTIES
    C_INCLUDE_WHAT_YOU_USE "${iwyu_path_and_options}")
  set_target_properties(
    neowmnetgraph PROPERTIES
    C_INCLUDE_WHAT_YOU_USE "${iwyu_path_and_options}")
endif()
