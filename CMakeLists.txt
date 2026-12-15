cmake_minimum_required(VERSION 3.24)
project(kompass_mcp VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
include(FetchContent)
set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
set(JSON_Install OFF CACHE BOOL "" FORCE)
FetchContent_Declare(nlohmann_json
  URL https://codeload.github.com/nlohmann/json/tar.gz/refs/tags/v3.11.3
  URL_HASH SHA256=0d8ef5af7f9794e3263480193c491549b2ba6cc74bb018906202ada498a79406)
FetchContent_MakeAvailable(nlohmann_json)
set(JSON_VALIDATOR_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(JSON_VALIDATOR_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(JSON_VALIDATOR_INSTALL OFF CACHE BOOL "" FORCE)
set(JSON_VALIDATOR_SHARED_LIBS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(json_schema_validator
  URL https://codeload.github.com/pboettch/json-schema-validator/tar.gz/refs/tags/2.3.0
  URL_HASH SHA256=2c00b50023c7d557cdaa71c0777f5bcff996c4efd7a539e58beaa4219fa2a5e1)
FetchContent_MakeAvailable(json_schema_validator)

# Embed schemas: the library has no runtime dependency on the source directory.
file(GLOB TOOL_SCHEMAS CONFIGURE_DEPENDS "src/tools/*.json")
set(SCHEMA_CATALOG "{")
set(SCHEMA_SEPARATOR "")
foreach(SCHEMA IN LISTS TOOL_SCHEMAS)
  get_filename_component(TOOL_NAME "${SCHEMA}" NAME_WE)
  file(READ "${SCHEMA}" SCHEMA_BODY)
  string(APPEND SCHEMA_CATALOG "${SCHEMA_SEPARATOR}\"${TOOL_NAME}\":${SCHEMA_BODY}")
  set(SCHEMA_SEPARATOR ",")
endforeach()
string(APPEND SCHEMA_CATALOG "}")
configure_file(src/core/schemas.hpp.in generated/kompass/schemas.hpp @ONLY)
file(GLOB TOOL_SOURCES CONFIGURE_DEPENDS "src/tools/*.cpp")
add_library(kompass_tools STATIC src/core/tool.cpp src/core/adapter.cpp
  src/mcp/server.cpp ${TOOL_SOURCES})
target_include_directories(kompass_tools PUBLIC include PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(kompass_tools PUBLIC nlohmann_json::nlohmann_json
  PRIVATE nlohmann_json_schema_validator::validator)
target_compile_options(kompass_tools PRIVATE -Wall -Wextra -Wpedantic -Werror)

include(CTest)
if(BUILD_TESTING)
  find_package(Python3 3.12 REQUIRED COMPONENTS Interpreter)
  add_executable(tool_test_driver tests/driver.cpp)
  target_link_libraries(tool_test_driver PRIVATE kompass_tools)
  target_compile_options(tool_test_driver PRIVATE -Wall -Wextra -Wpedantic -Werror)
  add_executable(core_tests tests/core.cpp)
  target_link_libraries(core_tests PRIVATE kompass_tools)
  add_test(NAME core COMMAND core_tests)
  add_test(NAME tools COMMAND "${Python3_EXECUTABLE}" -m pytest -q
    "${CMAKE_CURRENT_SOURCE_DIR}/tests" --driver=$<TARGET_FILE:tool_test_driver>)
endif()
