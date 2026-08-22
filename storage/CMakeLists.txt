cmake_minimum_required(VERSION 3.20)

project(
    distributeddb_storage
    VERSION 0.1.0
    LANGUAGES CXX
)

add_library(
    distributeddb_storage
    src/storage_engine.cpp
)

target_include_directories(
    distributeddb_storage
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(
    distributeddb_storage
    PUBLIC
    cxx_std_20
)

target_compile_options(
    distributeddb_storage
    PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

enable_testing()

add_executable(
    storage_engine_test
    tests/storage_engine_test.cpp
)

target_link_libraries(
    storage_engine_test
    PRIVATE
    distributeddb_storage
)

add_test(
    NAME storage_engine_test
    COMMAND storage_engine_test
)
