cmake_minimum_required(VERSION 3.25)
project(VOIP)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)
find_package(Protobuf CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(yaml-cpp CONFIG REQUIRED)
find_package(Boost CONFIG REQUIRED COMPONENTS filesystem system graph headers)
find_package(Opus CONFIG REQUIRED)

# Use MODULE for OpenSSL to match MeshNetwork's expectation
find_package(OpenSSL REQUIRED MODULE)

include(FetchContent)
FetchContent_Declare(
        mesh_network
        GIT_REPOSITORY https://github.com/SreeDan/MeshNetwork.git
        GIT_TAG        feature/timed-dedup
)
FetchContent_MakeAvailable(mesh_network)

# Auto generated protos
file(GLOB PROTO_FILES "${CMAKE_SOURCE_DIR}/proto/*.proto")
protobuf_generate_cpp(VOIP_PROTO_SRCS VOIP_PROTO_HDRS ${PROTO_FILES})

add_executable(VOIP
        src/main.cpp
        src/AudioDevice.cpp
        src/AudioCodec.cpp
        ${VOIP_PROTO_SRCS}
)

target_include_directories(VOIP PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(VOIP
        PRIVATE
        mesh_core
        Opus::opus
)