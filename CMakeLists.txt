cmake_minimum_required(VERSION 3.16)
project(ps4_ai_workbench_core LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(workbench_core
    src/workspace/workspace.cpp
    src/workspace/workspace_c.c
)
target_include_directories(workbench_core PUBLIC src)

include(CTest)
if(BUILD_TESTING)
    add_executable(workspace_tests tests/workspace_tests.cpp)
    target_link_libraries(workspace_tests PRIVATE workbench_core)
    add_test(NAME workspace_tests COMMAND workspace_tests)

    add_executable(workspace_c_tests tests/workspace_c_tests.c)
    target_link_libraries(workspace_c_tests PRIVATE workbench_core)
    add_test(NAME workspace_c_tests COMMAND workspace_c_tests)

    # Compile the native explorer against the exact public UI shape it consumes.
    # This is a syntax/ABI-surface check; the real Garlic UI is supplied by the pinned overlay.
    add_library(workbench_ui_compile OBJECT src/ui/workbench_app.c)
    target_include_directories(workbench_ui_compile PRIVATE tests/stubs src/workspace)
endif()
