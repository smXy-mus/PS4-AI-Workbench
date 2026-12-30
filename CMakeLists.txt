cmake_minimum_required(VERSION 3.16)
project(ps4_ai_workbench_core LANGUAGES C CXX)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_library(workbench_core
 src/workspace/workspace.cpp src/workspace/workspace_c.c src/workspace/proposals.c src/workspace/diff.c
 src/ai/workbench_tools.c src/ai/workbench_agent_protocol.c src/ai/workbench_agent_session.c
 src/ai/workbench_local_sink.c src/ai/workbench_model_backend.c src/ai/workbench_model_catalog.c src/ai/workbench_sha256.c)
target_include_directories(workbench_core PUBLIC src src/workspace src/ai)

# Optional pinned llama.cpp GGUF runtime. Set LLAMA_CPP_SOURCE_DIR to a
# checkout of ggml-org/llama.cpp at the revision documented in the spike.
set(LLAMA_CPP_SOURCE_DIR "" CACHE PATH "Path to pinned llama.cpp source")
if(LLAMA_CPP_SOURCE_DIR)
 set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
 set(GGML_STATIC ON CACHE BOOL "" FORCE)
 set(GGML_NATIVE OFF CACHE BOOL "" FORCE)
 set(GGML_OPENMP OFF CACHE BOOL "" FORCE)
 set(GGML_RPC OFF CACHE BOOL "" FORCE)
 set(GGML_BLAS OFF CACHE BOOL "" FORCE)
 set(GGML_ACCELERATE OFF CACHE BOOL "" FORCE)
 set(GGML_CPU_REPACK OFF CACHE BOOL "" FORCE)
 set(GGML_LLAMAFILE OFF CACHE BOOL "" FORCE)
 set(GGML_CUDA OFF CACHE BOOL "" FORCE)
 set(GGML_HIP OFF CACHE BOOL "" FORCE)
 set(GGML_VULKAN OFF CACHE BOOL "" FORCE)
 set(GGML_METAL OFF CACHE BOOL "" FORCE)
 set(GGML_SYCL OFF CACHE BOOL "" FORCE)
 set(LLAMA_BUILD_COMMON OFF CACHE BOOL "" FORCE)
 set(LLAMA_BUILD_TESTS OFF CACHE BOOL "" FORCE)
 set(LLAMA_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
 set(LLAMA_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
 set(LLAMA_BUILD_SERVER OFF CACHE BOOL "" FORCE)
 set(LLAMA_BUILD_APP OFF CACHE BOOL "" FORCE)
 set(LLAMA_OPENSSL OFF CACHE BOOL "" FORCE)
 set(LLAMA_SUBPROCESS OFF CACHE BOOL "" FORCE)
 add_subdirectory(${LLAMA_CPP_SOURCE_DIR} ${CMAKE_BINARY_DIR}/llama.cpp EXCLUDE_FROM_ALL)
 find_package(Threads REQUIRED)
 add_library(workbench_llama_backend STATIC src/ai/workbench_llama_backend.cpp)
 target_include_directories(workbench_llama_backend PRIVATE
  ${LLAMA_CPP_SOURCE_DIR}/include
  ${LLAMA_CPP_SOURCE_DIR}/ggml/include
  src src/workspace src/ai)
 target_compile_features(workbench_llama_backend PUBLIC cxx_std_17)
 target_link_libraries(workbench_llama_backend PRIVATE llama Threads::Threads)
 target_compile_definitions(workbench_llama_backend PRIVATE
  WB_LLAMA_CPP_PIN="7bbd213072979b31829186d401fdfd8bd917e655")
 # The host smoke executable links the backend and checks clean failure on
 # an absent model path. On PS4, compile the same adapter probe as an object:
 # OpenOrbis has no host libm/crt, and the final Garlic PKG performs the real
 # platform link with the PS4 system libraries.
 if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
  add_library(workbench_llama_backend_smoke OBJECT tests/workbench_llama_backend_smoke.cpp)
  target_include_directories(workbench_llama_backend_smoke PRIVATE
   ${LLAMA_CPP_SOURCE_DIR}/include ${LLAMA_CPP_SOURCE_DIR}/ggml/include
   src src/workspace src/ai)
  target_compile_features(workbench_llama_backend_smoke PRIVATE cxx_std_17)
 else()
  add_executable(workbench_llama_backend_smoke tests/workbench_llama_backend_smoke.cpp)
  target_link_libraries(workbench_llama_backend_smoke PRIVATE workbench_llama_backend workbench_core)
 endif()
endif()
# Pinned standalone HTTPS transport: libcurl 8.12.1 over mbedTLS 3.6.2.
set(MBEDTLS_SOURCE_DIR "" CACHE PATH "Path to pinned mbedTLS source")
set(CURL_SOURCE_DIR "" CACHE PATH "Path to pinned curl source")
if(MBEDTLS_SOURCE_DIR AND CURL_SOURCE_DIR)
 set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)
 set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
 set(MBEDTLS_FATAL_WARNINGS OFF CACHE BOOL "" FORCE)
 add_subdirectory(${MBEDTLS_SOURCE_DIR} ${CMAKE_BINARY_DIR}/mbedtls EXCLUDE_FROM_ALL)
 # OpenOrbis has a FreeBSD ABI but lacks sys/sysctl.h. Use the POSIX
 # /dev/urandom entropy provider rather than the FreeBSD sysctl provider.
 target_compile_options(mbedcrypto PRIVATE -U__FreeBSD__)
 set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
 set(BUILD_STATIC_LIBS ON CACHE BOOL "" FORCE)
 set(BUILD_CURL_EXE OFF CACHE BOOL "" FORCE)
 set(CURL_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
 set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
 set(CURL_ENABLE_SSL ON CACHE BOOL "" FORCE)
 set(CURL_USE_MBEDTLS ON CACHE BOOL "" FORCE)
 set(CURL_USE_OPENSSL OFF CACHE BOOL "" FORCE)
 set(CURL_USE_PKGCONFIG OFF CACHE BOOL "" FORCE)
 set(CURL_USE_CMAKECONFIG OFF CACHE BOOL "" FORCE)
 set(CURL_ZLIB OFF CACHE BOOL "" FORCE)
 set(CURL_BROTLI OFF CACHE BOOL "" FORCE)
 set(CURL_ZSTD OFF CACHE BOOL "" FORCE)
 set(CURL_USE_LIBPSL OFF CACHE BOOL "" FORCE)
 set(USE_LIBIDN2 OFF CACHE BOOL "" FORCE)
 set(CURL_DISABLE_FTP ON CACHE BOOL "" FORCE)
 set(CURL_DISABLE_FILE ON CACHE BOOL "" FORCE)
 set(CURL_DISABLE_LDAP ON CACHE BOOL "" FORCE)
 set(CURL_DISABLE_LDAPS ON CACHE BOOL "" FORCE)
 set(CURL_DISABLE_TELNET ON CACHE BOOL "" FORCE)
 set(CURL_DISABLE_DICT ON CACHE BOOL "" FORCE)
 set(CURL_DISABLE_TFTP ON CACHE BOOL "" FORCE)
 set(CURL_DISABLE_IMAP ON CACHE BOOL "" FORCE)
 set(CURL_DISABLE_POP3 ON CACHE BOOL "" FORCE)
 set(CURL_DISABLE_SMTP ON CACHE BOOL "" FORCE)
 set(CURL_DISABLE_GOPHER ON CACHE BOOL "" FORCE)
 set(CURL_DISABLE_SMB ON CACHE BOOL "" FORCE)
 set(CURL_DISABLE_MQTT ON CACHE BOOL "" FORCE)
 set(CURL_DISABLE_RTSP ON CACHE BOOL "" FORCE)
 set(CMAKE_SKIP_INSTALL_RULES ON)
 foreach(_tls_target mbedtls mbedx509 mbedcrypto)
  set_target_properties(${_tls_target} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
 endforeach()
 set(MBEDTLS_INCLUDE_DIR "${MBEDTLS_SOURCE_DIR}/include" CACHE PATH "" FORCE)
 # Pass archive paths, not CMake target names, into curl's exported static
 # target. The PS4 final link groups these archives explicitly.
 set(MBEDTLS_LIBRARY "${CMAKE_BINARY_DIR}/lib/libmbedtls.a" CACHE FILEPATH "" FORCE)
 set(MBEDX509_LIBRARY "${CMAKE_BINARY_DIR}/lib/libmbedx509.a" CACHE FILEPATH "" FORCE)
 set(MBEDCRYPTO_LIBRARY "${CMAKE_BINARY_DIR}/lib/libmbedcrypto.a" CACHE FILEPATH "" FORCE)
 # OpenOrbis exposes a FreeBSD-derived target triple but its sysroot is
 # intentionally incomplete. curl's feature probes cannot link test binaries
 # against this SDK, so provide the known socket/time ABI facts explicitly.
 # These definitions are scoped to curl only; they do not alter the app ABI.
 # OpenOrbis provides in_addr_t, but the cross-SDK cannot link curl's probe.
 # Seed curl's CMake feature result before add_subdirectory configures it.
 set(HAVE_IN_ADDR_T 1 CACHE INTERNAL "OpenOrbis provides in_addr_t" FORCE)
 set(_wb_curl_platform_defs
  HAVE_SYS_SOCKET_H=1 HAVE_NETINET_IN_H=1 HAVE_ARPA_INET_H=1
  HAVE_UNISTD_H=1 HAVE_NETDB_H=1
  HAVE_SYS_STAT_H=1 HAVE_FCNTL_H=1
  HAVE_FCNTL_O_NONBLOCK=1
  HAVE_SYS_TIME_H=1 HAVE_STRUCT_TIMEVAL=1
  HAVE_SYS_SELECT_H=1 HAVE_SELECT=1
  HAVE_RECV=1 HAVE_SEND=1
  RECV_TYPE_ARG1=int RECV_TYPE_ARG2=void* RECV_TYPE_ARG3=size_t
  RECV_TYPE_ARG4=int RECV_TYPE_RETV=ssize_t
  SEND_TYPE_ARG1=int SEND_QUAL_ARG2= SEND_TYPE_ARG2=const\ void*
  SEND_TYPE_ARG3=size_t SEND_TYPE_ARG4=int SEND_TYPE_RETV=ssize_t
  SIZEOF_CURL_OFF_T=8 SIZEOF_SIZE_T=8 SIZEOF_LONG=8
  SOL_IP=IPPROTO_IP)
 add_subdirectory(${CURL_SOURCE_DIR} ${CMAKE_BINARY_DIR}/curl EXCLUDE_FROM_ALL)
 if(TARGET libcurl_static)
  target_compile_definitions(libcurl_static PRIVATE ${_wb_curl_platform_defs})
 endif()
 if(TARGET libcurl_static)
  set_target_properties(libcurl_static PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
 elseif(TARGET libcurl)
  set_target_properties(libcurl PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
 endif()
 foreach(_tls_target mbedtls mbedx509 mbedcrypto)
  set_target_properties(${_tls_target} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
 endforeach()
 add_custom_target(workbench_https_transport DEPENDS libcurl_static mbedtls mbedx509 mbedcrypto)
endif()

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
 add_executable(workbench_sha256_tests tests/workbench_sha256_tests.c)
 target_link_libraries(workbench_sha256_tests PRIVATE workbench_core)
 add_test(NAME workbench_sha256_tests COMMAND workbench_sha256_tests)
 add_executable(ui_mouse_hit_test tests/ui_mouse_hit_test.c)
 add_test(NAME ui_mouse_hit_test COMMAND ui_mouse_hit_test)
 add_library(workbench_input_compile OBJECT src/ui/workbench_input_ps4.c)
 target_include_directories(workbench_input_compile PRIVATE tests/stubs src/ui)
 add_library(workbench_mouse_compile OBJECT src/ui/workbench_mouse_ps4.c)
 target_include_directories(workbench_mouse_compile PRIVATE tests/stubs src/ui)
 add_library(workbench_ui_compile OBJECT src/ui/workbench_app.c)
 if(WORKBENCH_GARLIC_UI_DIR)
  target_include_directories(workbench_ui_compile BEFORE PRIVATE ${WORKBENCH_GARLIC_UI_DIR} src/workspace src/ai)
 else()
  target_include_directories(workbench_ui_compile PRIVATE tests/stubs src/workspace src/ai)
 endif()
endif()
