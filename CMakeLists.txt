cmake_minimum_required(VERSION 3.21)
project(Ullakko VERSION 0.6.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Pdf Concurrent Test)

# Tunnistus ilman käyttöliittymää (testattava erikseen).
add_library(ullakko_ydin STATIC
    src/arvaus.cpp src/arvaus.h src/havainto.h
    src/merkit.cpp src/merkit.h
    src/tunnistus.cpp src/tunnistus.h
    src/verkkohaku.cpp src/verkkohaku.h
)
target_include_directories(ullakko_ydin PUBLIC src)
target_link_libraries(ullakko_ydin PUBLIC Qt6::Gui Qt6::Pdf PRIVATE Qt6::GuiPrivate)
if(WIN32)
    target_link_libraries(ullakko_ydin PUBLIC version crypt32 msi)
endif()

add_library(ullakko_ikkuna STATIC
    src/malli.cpp src/malli.h
    src/rivi.cpp src/rivi.h
    src/teemat.cpp src/teemat.h
    src/moduulit.cpp src/moduulit.h
    src/esikatselu.cpp src/esikatselu.h
    src/paletti.cpp src/paletti.h
    src/paaikkuna.cpp src/paaikkuna.h src/versio.h
)
target_link_libraries(ullakko_ikkuna PUBLIC ullakko_ydin Qt6::Widgets Qt6::Concurrent)

add_executable(Ullakko WIN32 src/main.cpp)
target_link_libraries(Ullakko PRIVATE ullakko_ikkuna)

if(MSVC)
    foreach(t ullakko_ydin ullakko_ikkuna Ullakko)
        target_compile_options(${t} PRIVATE /utf-8)
    endforeach()
endif()

enable_testing()
add_executable(testit tests/testit.cpp)
target_link_libraries(testit PRIVATE ullakko_ydin Qt6::Test Qt6::GuiPrivate)
if(MSVC)
    target_compile_options(testit PRIVATE /utf-8)
endif()
add_test(NAME testit COMMAND testit)
add_executable(ikkunatestit tests/ikkunatestit.cpp)
target_link_libraries(ikkunatestit PRIVATE ullakko_ikkuna Qt6::Test)
if(MSVC)
    target_compile_options(ikkunatestit PRIVATE /utf-8)
endif()
add_test(NAME ikkunatestit COMMAND ikkunatestit)

# Kehitystyökalu: pääikkuna kuvaksi.
add_executable(kuvaa tests/kuvaa.cpp)
target_link_libraries(kuvaa PRIVATE ullakko_ikkuna Qt6::Test)
