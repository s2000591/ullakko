cmake_minimum_required(VERSION 3.21)
project(Ullakko VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Pdf Concurrent Test)

# Tunnistus ilman käyttöliittymää (testattava erikseen).
add_library(ullakko_ydin STATIC
    src/arvaus.cpp src/arvaus.h src/havainto.h
    src/tunnistus.cpp src/tunnistus.h
)
target_include_directories(ullakko_ydin PUBLIC src)
target_link_libraries(ullakko_ydin PUBLIC Qt6::Gui Qt6::Pdf)
if(WIN32)
    target_link_libraries(ullakko_ydin PUBLIC version)
endif()

add_library(ullakko_ikkuna STATIC
    src/malli.cpp src/malli.h
    src/rivi.cpp src/rivi.h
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
target_link_libraries(testit PRIVATE ullakko_ydin Qt6::Test)
if(MSVC)
    target_compile_options(testit PRIVATE /utf-8)
endif()
add_test(NAME testit COMMAND testit)

# Kehitystyökalu: pääikkuna kuvaksi.
add_executable(kuvaa tests/kuvaa.cpp)
target_link_libraries(kuvaa PRIVATE ullakko_ikkuna)
