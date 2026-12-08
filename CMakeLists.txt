cmake_minimum_required(VERSION 3.16)
project(morphing_rover_project LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(morphing_optimizer
    src/main.cpp
    src/core/chromosome.cpp
    src/core/random.cpp
    src/optimizer/selection.cpp
    src/optimizer/random_search.cpp
    src/optimizer/evolution_strategy.cpp
    src/utils/evaluator_client.cpp
    src/utils/file_io.cpp
    src/utils/timer.cpp
)
target_include_directories(morphing_optimizer PRIVATE src)

include(CTest)
if(BUILD_TESTING)
    add_executable(test_chromosome
        tests/test_chromosome.cpp
        src/core/chromosome.cpp
        src/core/random.cpp
    )
    target_include_directories(test_chromosome PRIVATE src)
    add_test(NAME chromosome_validation COMMAND test_chromosome)

    add_executable(test_selection
        tests/test_selection.cpp
        src/optimizer/selection.cpp
    )
    target_include_directories(test_selection PRIVATE src)
    add_test(NAME fitness_selection COMMAND test_selection)

    add_executable(test_file_io
        tests/test_file_io.cpp
        src/utils/file_io.cpp
    )
    target_include_directories(test_file_io PRIVATE src)
    add_test(NAME checkpoint_state_io COMMAND test_file_io)
endif()
