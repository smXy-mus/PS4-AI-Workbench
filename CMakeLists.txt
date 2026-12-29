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
    src/workspace/proposals.c
    src/workspace/diff.c
    src/ai/workbench_tools.c
    src/ai/workbench_agent_protocol.c
    src/ai/workbench_agent_session.c
    src/ai/workbench_local_sink.c
    src/ai/workbench_model_backend.c
    src/ai/workbench_model_catalog.c
)
target_include_directories(workbench_core PUBLIC src src/workspace src/ai)

include(CTest)
if(BUILD_TESTING)
    add_executable(workspace_tests tests/workspace_tests.cpp)
    target_link_libraries(workspace_tests PRIVATE workbench_core)
    add_test(NAME workspace_tests COMMAND workspace_tests)

    add_executable(workspace_c_tests tests/workspace_c_tests.c)
    target_link_libraries(workspace_c_tests PRIVATE workbench_core)
    add_test(NAME workspace_c_tests COMMAND workspace_c_tests)

    add_executable(proposal_tests tests/proposal_tests.c)
    target_link_libraries(proposal_tests PRIVATE workbench_core)
    add_test(NAME proposal_tests COMMAND proposal_tests)

    add_executable(diff_tests tests/diff_tests.c)
    target_link_libraries(diff_tests PRIVATE workbench_core)
    add_test(NAME diff_tests COMMAND diff_tests)

    add_executable(workbench_tools_tests tests/workbench_tools_tests.c)
    target_link_libraries(workbench_tools_tests PRIVATE workbench_core)
    add_test(NAME workbench_tools_tests COMMAND workbench_tools_tests)

    add_executable(workbench_agent_protocol_tests tests/workbench_agent_protocol_tests.c)
    target_link_libraries(workbench_agent_protocol_tests PRIVATE workbench_core)
    add_test(NAME workbench_agent_protocol_tests COMMAND workbench_agent_protocol_tests)

    add_executable(workbench_agent_execution_tests tests/workbench_agent_execution_tests.c)
    target_link_libraries(workbench_agent_execution_tests PRIVATE workbench_core)
    add_test(NAME workbench_agent_execution_tests COMMAND workbench_agent_execution_tests)

    add_executable(workbench_agent_session_tests tests/workbench_agent_session_tests.c)
    target_link_libraries(workbench_agent_session_tests PRIVATE workbench_core)
    add_test(NAME workbench_agent_session_tests COMMAND workbench_agent_session_tests)

    add_executable(workbench_local_sink_tests tests/workbench_local_sink_tests.c)
    target_link_libraries(workbench_local_sink_tests PRIVATE workbench_core)
    add_test(NAME workbench_local_sink_tests COMMAND workbench_local_sink_tests)

    add_executable(workbench_model_backend_tests tests/workbench_model_backend_tests.c)
    target_link_libraries(workbench_model_backend_tests PRIVATE workbench_core)
    add_test(NAME workbench_model_backend_tests COMMAND workbench_model_backend_tests)

    add_executable(workbench_model_catalog_tests tests/workbench_model_catalog_tests.c)
    target_link_libraries(workbench_model_catalog_tests PRIVATE workbench_core)
    add_test(NAME workbench_model_catalog_tests COMMAND workbench_model_catalog_tests)

    add_executable(ui_mouse_hit_test tests/ui_mouse_hit_test.c)
    add_test(NAME ui_mouse_hit_test COMMAND ui_mouse_hit_test)

    # Prefer the real pinned Garlic UI header in CI. The stub remains a local fallback.
    add_library(workbench_input_compile OBJECT src/ui/workbench_input_ps4.c)
    target_include_directories(workbench_input_compile PRIVATE tests/stubs src/ui)

    add_library(workbench_mouse_compile OBJECT src/ui/workbench_mouse_ps4.c)
    target_include_directories(workbench_mouse_compile PRIVATE tests/stubs src/ui)

    add_library(workbench_ui_compile OBJECT src/ui/workbench_app.c)
    if(WORKBENCH_GARLIC_UI_DIR)
        target_include_directories(workbench_ui_compile BEFORE PRIVATE
            ${WORKBENCH_GARLIC_UI_DIR} src/workspace)
    else()
        target_include_directories(workbench_ui_compile PRIVATE tests/stubs src/workspace)
    endif()
endif()
