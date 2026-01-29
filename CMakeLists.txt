cmake_minimum_required(VERSION 3.25)
project(VOIP)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Protobuf CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(yaml-cpp CONFIG REQUIRED)
find_package(Boost CONFIG REQUIRED COMPONENTS filesystem system graph headers)

include(FetchContent)
FetchContent_Declare(
        mesh_network
        GIT_REPOSITORY https://github.com/SreeDan/MeshNetwork.git
        GIT_TAG        main
)
FetchContent_MakeAvailable(mesh_network)

# Auto generated protos
file(GLOB PROTO_FILES "${CMAKE_SOURCE_DIR}/proto/*.proto")
protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${PROTO_FILES})

add_executable(VOIP main.cpp)

target_link_libraries(VOIP PRIVATE mesh_core)
