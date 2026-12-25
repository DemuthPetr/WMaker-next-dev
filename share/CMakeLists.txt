# Copyright (c) 2026 Philipp Kaeser (kaeser@gubbe.ch)
# Copyright 2024 Google LLC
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
include(EmbedBinary)
embedbinary_add_library(
  embedded_theme
  "theme"
  "${CMAKE_CURRENT_SOURCE_DIR}/Themes/Default.plist")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/neowmaker.desktop.in"
  "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.desktop"
  @ONLY)
# Install to both wayland-sessions/ and applications/ -- it can run in windowed
# mode.
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/wayland-sessions")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/neowmaker.wlmbattery.desktop.in"
  "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmbattery.desktop"
  @ONLY)
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmbattery.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/neowmaker.wlmclock.desktop.in"
  "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmclock.desktop"
  @ONLY)
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmclock.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/neowmaker.wlmcpugraph.desktop.in"
  "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmcpugraph.desktop"
  @ONLY)
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmcpugraph.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/neowmaker.wlmnetgraph.desktop.in"
  "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmnetgraph.desktop"
  @ONLY)
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmnetgraph.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/neowmaker.wlmmemgraph.desktop.in"
  "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmmemgraph.desktop"
  @ONLY)
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmmemgraph.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/neowmaker.wlmeyes.desktop.in"
  "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmeyes.desktop"
  @ONLY)
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmeyes.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
find_program(DESKTOP_FILE_VALIDATOR NAMES desktop-file-validate OPTIONAL)
if(DESKTOP_FILE_VALIDATOR)
  add_test(
    NAME wlmaker_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST wlmaker_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
  add_test(
    NAME wlmbattery_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmbattery.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST wlmbattery_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
  add_test(
    NAME wlmclock_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmclock.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST wlmclock_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
  add_test(
    NAME wlmcpugraph_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmcpugraph.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST wlmcpugraph_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
  add_test(
    NAME wlmnetgraph_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmnetgraph.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST wlmnetgraph_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
  add_test(
    NAME wlmmemgraph_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmmemgraph.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST wlmmemgraph_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
  add_test(
    NAME wlmeyes_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.wlmeyes.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST wlmeyes_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
else()
  message(STATUS "Skipping .desktop file validation -- `desktop-file-validate` not found")
endif()

find_program(APPSTREAMCLI NAMES appstreamcli OPTIONAL)
if(APPSTREAMCLI)
  add_test(
    NAME wlmaker_metainfo_test
    COMMAND "${APPSTREAMCLI}" validate "${CMAKE_CURRENT_SOURCE_DIR}/io.github.demuthpetr.neowmaker.metainfo.xml")
else()
  message(STATUS "Skipping AppStream metadata validation -- `appstreamcli` not found")
endif()

# Found in Debian's gnustep-base-runtime. Using to keep plist format consistent
# with what GNUstep expects. Optional.
find_program(PLDES pldes)
if(PLDES)
  add_test(
    NAME theme_default_plist_test
    COMMAND "${PLDES}" "${CMAKE_CURRENT_SOURCE_DIR}/Themes/Default.plist")
  set_property(
    TEST theme_default_plist_test
    PROPERTY FAIL_REGULAR_EXPRESSION "${pldes_failure_regex}")
  add_test(
    NAME theme_debian_plist_test
    COMMAND "${PLDES}" "${CMAKE_CURRENT_SOURCE_DIR}/Themes/Debian.plist")
  set_property(
    TEST theme_debian_plist_test
    PROPERTY FAIL_REGULAR_EXPRESSION "${pldes_failure_regex}")
  add_test(
    NAME theme_debian_larger_plist_test
    COMMAND "${PLDES}" "${CMAKE_CURRENT_SOURCE_DIR}/Themes/DebianLarger.plist")
  set_property(
    TEST theme_debian_larger_plist_test
    PROPERTY FAIL_REGULAR_EXPRESSION "${pldes_failure_regex}")
  add_test(
    NAME theme_debian_double_plist_test
    COMMAND "${PLDES}" "${CMAKE_CURRENT_SOURCE_DIR}/Themes/DebianDouble.plist")
  set_property(
    TEST theme_debian_double_plist_test
    PROPERTY FAIL_REGULAR_EXPRESSION "${pldes_failure_regex}")
endif()
install(FILES
  "neowmaker.svg"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps")
install(FILES
  "neowmaker-48x48.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/48x48/apps"
  RENAME "neowmaker.png")
install(FILES
  "neowmaker-64x64.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/64x64/apps"
  RENAME "neowmaker.png")
install(FILES
  "wlmbattery-64x64.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/64x64/apps"
  RENAME "wlmbattery.png")
install(FILES
  "wlmclock-64x64.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/64x64/apps"
  RENAME "wlmclock.png")
install(FILES
  "wlmcpugraph-64x64.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/64x64/apps"
  RENAME "wlmcpugraph.png")
install(FILES
  "wlmmemgraph-64x64.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/64x64/apps"
  RENAME "wlmmemgraph.png")
install(FILES
  "wlmnetgraph-64x64.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/64x64/apps"
  RENAME "wlmnetgraph.png")
install(FILES
  "wlmeyes-64x64.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/64x64/apps"
  RENAME "wlmeyes.png")
install(FILES
  "neowmaker/icons/chrome-56x56.png"
  "neowmaker/icons/chromium-56x56.png"
  "neowmaker/icons/clip-56x56.png"
  "neowmaker/icons/firefox-56x56.png"
  "neowmaker/icons/show-desktop-56x56.png"
  "neowmaker/icons/terminal-56x56.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/neowmaker/icons")
install(
  FILES
  "Themes/Default.plist"
  "Themes/Debian.plist"
  "Themes/DebianLarger.plist"
  "Themes/DebianDouble.plist"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/neowmaker/Themes")

install(
  FILES "io.github.demuthpetr.neowmaker.metainfo.xml"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/metainfo")
