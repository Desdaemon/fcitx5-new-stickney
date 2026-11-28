cmake_minimum_required(VERSION 3.21)
project(fcitx5-new-stickney VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

find_package(Fcitx5Core REQUIRED)

add_library(newstickney MODULE centershift.cpp)
target_link_libraries(newstickney Fcitx5::Core)

install(TARGETS newstickney DESTINATION "${FCITX_INSTALL_ADDONDIR}" COMPONENT layout)
install(FILES newstickney.conf DESTINATION "${FCITX_INSTALL_PKGDATADIR}/addon" COMPONENT layout)
install(FILES new-stickney.sty new-stickney-small-ya-yu.sty DESTINATION "${FCITX_INSTALL_PKGDATADIR}/anthy" COMPONENT layout)

include(GNUInstallDirs)
set(TUTOR_WORDS "${CMAKE_CURRENT_SOURCE_DIR}/tutor/words.json" CACHE FILEPATH "Tutor word list, built by tutor/build_words.py")
if(NOT EXISTS "${TUTOR_WORDS}")
  message(WARNING "${TUTOR_WORDS} not found, so the tutor is not installed. Build it with tutor/build_words.py; see README.md.")
  return()
endif()
set(TUTOR_DIR "${CMAKE_INSTALL_FULL_DATADIR}/${PROJECT_NAME}/tutor")
# Chromium names an --app window after its file path.
string(REPLACE "/" "_" TUTOR_APP_ID "chrome-_${TUTOR_DIR}/new-stickney-tutor.html-Default")
configure_file(tutor/new-stickney-tutor.in new-stickney-tutor @ONLY)
configure_file(tutor/new-stickney-tutor.desktop.in new-stickney-tutor.desktop @ONLY)
install(FILES tutor/new-stickney-tutor.html DESTINATION "${TUTOR_DIR}" COMPONENT tutor)
install(FILES "${TUTOR_WORDS}" DESTINATION "${TUTOR_DIR}" RENAME words.json COMPONENT tutor)
install(PROGRAMS "${CMAKE_CURRENT_BINARY_DIR}/new-stickney-tutor" DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT tutor)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/new-stickney-tutor.desktop" DESTINATION "${CMAKE_INSTALL_DATADIR}/applications" COMPONENT tutor)
install(FILES tutor/new-stickney-tutor.svg DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps" COMPONENT tutor)
