cmake_minimum_required(VERSION 3.16)
project(rf_network_planner LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options($<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>)

option(RF_ENABLE_OPENMP "Enable OpenMP parallelism when available" ON)
add_library(rf_core
    cpp_core/src/geo.cpp
    cpp_core/src/antenna.cpp
    cpp_core/src/propagation.cpp
    cpp_core/src/planner.cpp)
target_include_directories(rf_core PUBLIC cpp_core/include)
if(RF_ENABLE_OPENMP)
    find_package(OpenMP QUIET)
    if(OpenMP_CXX_FOUND)
        target_link_libraries(rf_core PUBLIC OpenMP::OpenMP_CXX)
        target_compile_definitions(rf_core PUBLIC RF_HAS_OPENMP=1)
    endif()
endif()

add_executable(rf_planner cpp_core/src/main.cpp)
target_link_libraries(rf_planner PRIVATE rf_core)
add_executable(test_models cpp_core/tests/test_models.cpp)
target_link_libraries(test_models PRIVATE rf_core)
enable_testing()
add_test(NAME rf_models COMMAND test_models)
