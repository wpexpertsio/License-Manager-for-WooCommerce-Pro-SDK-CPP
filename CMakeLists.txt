cmake_minimum_required(VERSION 3.16)
project(lmfwc-sdk VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
  nlohmann_json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

find_package(CURL REQUIRED)

add_library(lmfwc
  src/http_client.cpp
  src/response_handler.cpp
  src/license_manager_public_client.cpp
)

target_include_directories(lmfwc
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(lmfwc
  PUBLIC
    CURL::libcurl
    nlohmann_json::nlohmann_json
)

option(LMW_BUILD_INTEGRATION_RUNNER "Build bin/integration_runner for endpoint testing" ON)
if(LMW_BUILD_INTEGRATION_RUNNER)
  add_executable(lmw_integration_runner bin/integration_runner.cpp)
  target_link_libraries(lmw_integration_runner PRIVATE lmfwc)
endif()

install(TARGETS lmfwc
  EXPORT lmfwcTargets
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)
install(DIRECTORY include/lmfwc DESTINATION include)
