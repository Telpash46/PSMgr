cmake_minimum_required(VERSION 3.16)
project(PassVault LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Sql Concurrent)
find_package(OpenSSL REQUIRED)

message(STATUS "Using Qt6 CMake directory: ${Qt6_DIR}")

file(GLOB_RECURSE SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
file(GLOB_RECURSE HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.h)

add_executable(PassVault WIN32 ${SOURCES} ${HEADERS})

target_include_directories(PassVault PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
)

target_link_libraries(PassVault PRIVATE
    Qt6::Widgets
    Qt6::Network
    Qt6::Sql
    Qt6::Concurrent
    OpenSSL::Crypto
)

if(WIN32)
    target_link_libraries(PassVault PRIVATE
        runtimeobject
        windowsapp
        ole32
        uuid
    )
endif()

if(MSVC)
    target_compile_options(PassVault PRIVATE /utf-8 /permissive-)
endif()

add_custom_command(TARGET PassVault POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/resources"
            "$<TARGET_FILE_DIR:PassVault>/resources"
    COMMENT "Copying resources next to PassVault"
)
