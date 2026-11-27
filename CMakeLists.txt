cmake_minimum_required(VERSION 3.21)
project(fcitx5-new-stickney VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

find_package(Fcitx5Core REQUIRED)

add_library(newstickney MODULE centershift.cpp)
target_link_libraries(newstickney Fcitx5::Core)

install(TARGETS newstickney DESTINATION "${FCITX_INSTALL_ADDONDIR}")
install(FILES newstickney.conf DESTINATION "${FCITX_INSTALL_PKGDATADIR}/addon")
install(FILES new-stickney.sty new-stickney-small-ya-yu.sty DESTINATION "${FCITX_INSTALL_PKGDATADIR}/anthy")
