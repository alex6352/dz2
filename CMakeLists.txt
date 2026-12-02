cmake_minimum_required(VERSION 3.16)
project(dz2 LANGUAGES CXX)

add_executable(hash_lab
    src/main.cpp
    src/hash_tables.cpp
    src/random_utils.cpp
    src/experiment.cpp
    src/self_checks.cpp
)
target_include_directories(hash_lab PRIVATE include)
set_target_properties(hash_lab PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

if(MSVC)
    target_compile_options(hash_lab PRIVATE /W4 /permissive- /utf-8)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(hash_lab PRIVATE -Wall -Wextra -Wpedantic)
endif()
