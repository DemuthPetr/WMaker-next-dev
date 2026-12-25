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
  "${CMAKE_CURRENT_SOURCE_DIR}/neowmaker.neowmbattery.desktop.in"
  "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmbattery.desktop"
  @ONLY)
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmbattery.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/neowmaker.neowmclock.desktop.in"
  "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmclock.desktop"
  @ONLY)
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmclock.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/neowmaker.neowmcpugraph.desktop.in"
  "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmcpugraph.desktop"
  @ONLY)
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmcpugraph.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/neowmaker.neowmnetgraph.desktop.in"
  "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmnetgraph.desktop"
  @ONLY)
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmnetgraph.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/neowmaker.neowmmemgraph.desktop.in"
  "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmmemgraph.desktop"
  @ONLY)
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmmemgraph.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/neowmaker.neowmeyes.desktop.in"
  "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmeyes.desktop"
  @ONLY)
install(
  FILES "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmeyes.desktop"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
find_program(DESKTOP_FILE_VALIDATOR NAMES desktop-file-validate OPTIONAL)
if(DESKTOP_FILE_VALIDATOR)
  add_test(
    NAME neowmaker_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST neowmaker_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
  add_test(
    NAME neowmbattery_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmbattery.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST neowmbattery_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
  add_test(
    NAME neowmclock_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmclock.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST neowmclock_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
  add_test(
    NAME neowmcpugraph_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmcpugraph.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST neowmcpugraph_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
  add_test(
    NAME neowmnetgraph_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmnetgraph.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST neowmnetgraph_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
  add_test(
    NAME neowmmemgraph_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmmemgraph.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST neowmmemgraph_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
  add_test(
    NAME neowmeyes_desktop_test
    COMMAND "${DESKTOP_FILE_VALIDATOR}" "${CMAKE_CURRENT_BINARY_DIR}/neowmaker.neowmeyes.desktop")
  # We also want to report errors that are not "fatal" yet.
  set_property(
    TEST neowmeyes_desktop_test
    PROPERTY FAIL_REGULAR_EXPRESSION " error: ")
else()
  message(STATUS "Skipping .desktop file validation -- `desktop-file-validate` not found")
endif()

find_program(APPSTREAMCLI NAMES appstreamcli OPTIONAL)
if(APPSTREAMCLI)
  add_test(
    NAME neowmaker_metainfo_test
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
  "neowmbattery-64x64.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/64x64/apps"
  RENAME "neowmbattery.png")
install(FILES
  "neowmclock-64x64.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/64x64/apps"
  RENAME "neowmclock.png")
install(FILES
  "neowmcpugraph-64x64.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/64x64/apps"
  RENAME "neowmcpugraph.png")
install(FILES
  "neowmmemgraph-64x64.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/64x64/apps"
  RENAME "neowmmemgraph.png")
install(FILES
  "neowmnetgraph-64x64.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/64x64/apps"
  RENAME "neowmnetgraph.png")
install(FILES
  "neowmeyes-64x64.png"
  DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/64x64/apps"
  RENAME "neowmeyes.png")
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
