cmake_minimum_required(VERSION 3.16)
project(morphing_rover_project LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(morphing_optimizer
    src/main.cpp
    src/core/chromosome.cpp
    src/core/random.cpp
    src/utils/evaluator_client.cpp
    src/utils/timer.cpp
)
target_include_directories(morphing_optimizer PRIVATE src)

include(CTest)
if(BUILD_TESTING)
    add_executable(test_chromosome
        tests/test_chromosome.cpp
        src/core/chromosome.cpp
    )
    target_include_directories(test_chromosome PRIVATE src)
    add_test(NAME chromosome_validation COMMAND test_chromosome)
endif()
