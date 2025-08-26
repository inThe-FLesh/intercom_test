cmake_minimum_required(VERSION 3.16)
project(IntercomTestSender CXX)

# Standards / toolchain
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_C_COMPILER clang)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_COMPILER_LAUNCHER ccache)
set(CMAKE_CXX_COMPILER_LAUNCHER ccache)
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -march=native")

# ---- Dependencies ----
# nlohmann_json via CMake config package (provided by nlohmann-json3-dev)
find_package(nlohmann_json 3.2.0 REQUIRED) # target: nlohmann_json::nlohmann_json

# libmosquitto (use pkg-config if available, else plain find_library)
find_package(PkgConfig)
if(PKG_CONFIG_FOUND)
  pkg_check_modules(MOSQ QUIET IMPORTED_TARGET libmosquitto)
endif()
if(TARGET PkgConfig::MOSQ)
  set(MOSQUITTO_LIB PkgConfig::MOSQ)
else()
  find_library(MOSQUITTO_LIB mosquitto REQUIRED)
endif()

# ---- Library ----
# Add your sources here
set(INTERCOM_SOURCES
  src/MqttPublisher.cpp
  src/MessageDivider.cpp
)

add_library(${PROJECT_NAME}_lib ${INTERCOM_SOURCES})
set_target_properties(${PROJECT_NAME}_lib PROPERTIES POSITION_INDEPENDENT_CODE ON)

find_package(spdlog REQUIRED)

target_include_directories(${PROJECT_NAME}_lib
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(${PROJECT_NAME}_lib
  PUBLIC
    nlohmann_json::nlohmann_json
    ${MOSQUITTO_LIB}
    spdlog::spdlog
)

# Optional: build tiny test apps that use the lib
add_executable(intercom_pub  src/pub.cpp)
add_executable(intercom_sub  src/sub.cpp)
target_link_libraries(intercom_pub PRIVATE ${PROJECT_NAME}_lib)
target_link_libraries(intercom_sub PRIVATE ${PROJECT_NAME}_lib)

# Optional install
install(TARGETS ${PROJECT_NAME}_lib intercom_pub intercom_sub
  RUNTIME DESTINATION bin
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
)
install(DIRECTORY include/ DESTINATION include)
