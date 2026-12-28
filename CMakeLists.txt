cmake_minimum_required(VERSION 3.16)
project(ps4_ai_workbench_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(workbench_core
    src/workspace/workspace.cpp
)
target_include_directories(workbench_core PUBLIC src)

include(CTest)
if(BUILD_TESTING)
    add_executable(workspace_tests tests/workspace_tests.cpp)
    target_link_libraries(workspace_tests PRIVATE workbench_core)
    add_test(NAME workspace_tests COMMAND workspace_tests)
endif()
