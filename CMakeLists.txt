cmake_minimum_required(VERSION 3.16)
project(av1rec LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia)

add_executable(av1rec
    src/main.cpp
    src/MainWindow.cpp
    src/RegionOverlay.cpp
    src/Recorder.cpp
    translations/translations.qrc
)

target_link_libraries(av1rec PRIVATE Qt6::Widgets Qt6::Multimedia)

# Headless test for the region-selection overlay.
enable_testing()
find_package(Qt6 REQUIRED COMPONENTS Test)
add_executable(overlaytest test/overlaytest.cpp src/RegionOverlay.cpp)
target_link_libraries(overlaytest PRIVATE Qt6::Widgets Qt6::Test)
target_include_directories(overlaytest PRIVATE src)
add_test(NAME overlaytest COMMAND overlaytest)
set_tests_properties(overlaytest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Manual probe: verifies the portal screen-capture path end to end.
add_executable(capturetest test/capturetest.cpp)
target_link_libraries(capturetest PRIVATE Qt6::Gui Qt6::Multimedia)

install(TARGETS av1rec RUNTIME DESTINATION bin)
install(FILES io.github.paju1986.av1rec.desktop
        DESTINATION share/applications)
install(FILES io.github.paju1986.av1rec.metainfo.xml
        DESTINATION share/metainfo)
foreach(sz 64 128 256 512)
    install(FILES icons/icon-${sz}.png
            DESTINATION share/icons/hicolor/${sz}x${sz}/apps
            RENAME io.github.paju1986.av1rec.png)
endforeach()
add_executable(stopstest test/stopstest.cpp)
target_link_libraries(stopstest PRIVATE Qt6::Core Qt6::Gui)
