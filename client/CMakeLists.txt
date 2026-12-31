cmake_minimum_required(VERSION 3.21)
project(printedge-client LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network)
find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)

find_program(PROTOC_EXECUTABLE NAMES protoc REQUIRED)
find_program(GRPC_CPP_PLUGIN NAMES grpc_cpp_plugin REQUIRED)

set(PROTO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../server/proto")
set(PROTO_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${PROTO_GEN_DIR}")

set(PROTO_MESSAGES
    "${PROTO_ROOT}/auth/message.proto"
    "${PROTO_ROOT}/printer/message.proto"
    "${PROTO_ROOT}/usb/message.proto"
    "${PROTO_ROOT}/admin/message.proto"
    "${PROTO_ROOT}/logs/message.proto"
)

set(PROTO_SERVICES
    "${PROTO_ROOT}/auth/auth.proto"
    "${PROTO_ROOT}/printer/printer.proto"
    "${PROTO_ROOT}/usb/usb.proto"
    "${PROTO_ROOT}/admin/admin.proto"
    "${PROTO_ROOT}/logs/logs.proto"
)

set(GENERATED_SRCS)
set(GENERATED_HDRS)

foreach(PROTO_FILE ${PROTO_MESSAGES})
    file(RELATIVE_PATH REL_PROTO "${PROTO_ROOT}" "${PROTO_FILE}")
    string(REGEX REPLACE "\\.proto$" "" REL_BASE "${REL_PROTO}")
    set(PB_CC "${PROTO_GEN_DIR}/${REL_BASE}.pb.cc")
    set(PB_H "${PROTO_GEN_DIR}/${REL_BASE}.pb.h")

    add_custom_command(
        OUTPUT "${PB_CC}" "${PB_H}"
        COMMAND "${PROTOC_EXECUTABLE}"
        ARGS --proto_path="${PROTO_ROOT}"
             --cpp_out="${PROTO_GEN_DIR}"
             "${PROTO_FILE}"
        DEPENDS "${PROTO_FILE}"
        COMMENT "Generating protobuf C++ for ${REL_PROTO}"
    )
    list(APPEND GENERATED_SRCS "${PB_CC}")
    list(APPEND GENERATED_HDRS "${PB_H}")
endforeach()

foreach(PROTO_FILE ${PROTO_SERVICES})
    file(RELATIVE_PATH REL_PROTO "${PROTO_ROOT}" "${PROTO_FILE}")
    string(REGEX REPLACE "\\.proto$" "" REL_BASE "${REL_PROTO}")
    set(PB_CC "${PROTO_GEN_DIR}/${REL_BASE}.pb.cc")
    set(PB_H "${PROTO_GEN_DIR}/${REL_BASE}.pb.h")
    set(GRPC_CC "${PROTO_GEN_DIR}/${REL_BASE}.grpc.pb.cc")
    set(GRPC_H "${PROTO_GEN_DIR}/${REL_BASE}.grpc.pb.h")

    add_custom_command(
        OUTPUT "${PB_CC}" "${PB_H}" "${GRPC_CC}" "${GRPC_H}"
        COMMAND "${PROTOC_EXECUTABLE}"
        ARGS --proto_path="${PROTO_ROOT}"
             --cpp_out="${PROTO_GEN_DIR}"
             --grpc_out="${PROTO_GEN_DIR}"
             --plugin=protoc-gen-grpc="${GRPC_CPP_PLUGIN}"
             "${PROTO_FILE}"
        DEPENDS "${PROTO_FILE}"
        COMMENT "Generating gRPC C++ for ${REL_PROTO}"
    )
    list(APPEND GENERATED_SRCS "${PB_CC}" "${GRPC_CC}")
    list(APPEND GENERATED_HDRS "${PB_H}" "${GRPC_H}")
endforeach()

file(GLOB_RECURSE CLIENT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp"
)

add_executable(printedge-client
    ${CLIENT_SOURCES}
    ${GENERATED_SRCS}
    ${GENERATED_HDRS}
)

target_include_directories(printedge-client PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${PROTO_GEN_DIR}"
)

target_link_libraries(printedge-client PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
    gRPC::grpc++
    protobuf::libprotobuf
)
