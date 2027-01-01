cmake_minimum_required(VERSION 3.16)

project(
    SilKitSomeIp
    VERSION 0.1.0
    LANGUAGES CXX
)

# ==================================================
# 1. C++ Standard
# ==================================================

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


# ==================================================
# 2. Find SIL Kit
# ==================================================

find_package(
    SilKit
    CONFIG
    REQUIRED
)


# ==================================================
# 3. SOME/IP Core Library
# ==================================================

add_library(
    SilKitSomeIp
    STATIC

    src/api/SomeIpController.cpp
    src/api/SomeIpFactory.cpp

    src/core/SomeIpCodec.cpp
    src/discovery/SomeIpSdCodec.cpp
    src/serialization/serialize.cpp
    src/serialization/deserialize.cpp
)

add_library(
    SilKitSomeIp::SilKitSomeIp
    ALIAS SilKitSomeIp
)

target_include_directories(
    SilKitSomeIp

    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include

    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/api
        ${CMAKE_CURRENT_SOURCE_DIR}/src/core
        ${CMAKE_CURRENT_SOURCE_DIR}/src/discovery
        ${CMAKE_CURRENT_SOURCE_DIR}/src/serialization
        ${CMAKE_CURRENT_SOURCE_DIR}/src/silkit
        ${CMAKE_CURRENT_SOURCE_DIR}/src/transport
)

target_compile_features(
    SilKitSomeIp
    PUBLIC
        cxx_std_17
)


# ==================================================
# 4. SIL Kit Ethernet Transport Library
# ==================================================

add_library(
    SilKitSomeIpTransport
    STATIC

    src/silkit/SilKitEthernetAdapter.cpp
    src/transport/SilKitUdpTransport.cpp
)

add_library(
    SilKitSomeIp::Transport
    ALIAS SilKitSomeIpTransport
)

target_include_directories(
    SilKitSomeIpTransport

    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include

    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/silkit
        ${CMAKE_CURRENT_SOURCE_DIR}/src/transport
)

target_compile_features(
    SilKitSomeIpTransport
    PUBLIC
        cxx_std_17
)

target_link_libraries(
    SilKitSomeIpTransport

    PUBLIC
        SilKit::SilKit
)

target_link_libraries(
    SilKitSomeIp

    PUBLIC
        SilKitSomeIp::Transport
)


# ==================================================
# 5. Ethernet Network Simulator Library
# ==================================================

add_library(
    SilKitSomeIpNetworkSimulator
    STATIC

    network-simulator/EthernetNetworkSimulator.cpp
)

add_library(
    SilKitSomeIp::NetworkSimulator
    ALIAS SilKitSomeIpNetworkSimulator
)

target_include_directories(
    SilKitSomeIpNetworkSimulator

    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/network-simulator

    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(
    SilKitSomeIpNetworkSimulator

    PUBLIC
        SilKit::SilKit
)

add_executable(
    EthernetNetworkSimulator
    network-simulator/main.cpp
)

target_include_directories(
    EthernetNetworkSimulator
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/network-simulator
)

target_link_libraries(
    EthernetNetworkSimulator
    PRIVATE
        SilKitSomeIp::NetworkSimulator
)


# ==================================================
# 5. Compiler Warnings
# ==================================================

if(MSVC)

    target_compile_options(
        SilKitSomeIp
        PRIVATE /W4
    )

    target_compile_options(
        SilKitSomeIpTransport
        PRIVATE /W4
    )

else()

    target_compile_options(
        SilKitSomeIp
        PRIVATE
            -Wall
            -Wextra
            -Wpedantic
    )

    target_compile_options(
        SilKitSomeIpTransport
        PRIVATE
            -Wall
            -Wextra
            -Wpedantic
    )

endif()


# ==================================================
# 6. Testing
# ==================================================

include(CTest)

if(BUILD_TESTING)

    # ----------------------------------------------
    # Phase 1 API Tests
    # ----------------------------------------------

    add_executable(
        api_tests
        tests/api_tests.cpp
    )

    target_link_libraries(
        api_tests
        PRIVATE
            SilKitSomeIp::SilKitSomeIp
    )

    add_test(
        NAME SomeIpApiTests
        COMMAND api_tests
    )


    # ----------------------------------------------
    # Phase 2 Protocol Tests
    # ----------------------------------------------

    add_executable(
        protocol_tests
        tests/protocol_tests.cpp
    )

    target_include_directories(
        protocol_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    )

    target_link_libraries(
        protocol_tests
        PRIVATE
            SilKitSomeIp::SilKitSomeIp
    )

    add_test(
        NAME SomeIpProtocolTests
        COMMAND protocol_tests
    )

    # ----------------------------------------------
    # Phase 3 Serialization Tests
    # ----------------------------------------------

    add_executable(
        serialization_tests
        tests/serialization_tests.cpp
    )

    target_include_directories(
        serialization_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src/serialization
    )

    target_link_libraries(
        serialization_tests
        PRIVATE
            SilKitSomeIp::SilKitSomeIp
    )

    add_test(
        NAME SomeIpSerializationTests
        COMMAND serialization_tests
    )

    # ----------------------------------------------
    # Phase 3 Deserialization Tests
    # ----------------------------------------------

    add_executable(
        deserialization_tests
        tests/deserialization_tests.cpp
    )

    target_include_directories(
        deserialization_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src/serialization
    )

    target_link_libraries(
        deserialization_tests
        PRIVATE
            SilKitSomeIp::SilKitSomeIp
    )

    add_test(
        NAME SomeIpDeserializationTests
        COMMAND deserialization_tests
    )

    # ----------------------------------------------
    # Phase 5 Network Simulator Header Test
    # ----------------------------------------------

    add_executable(
        network_simulator_header_tests
        tests/network_simulator_header_tests.cpp
    )

    target_include_directories(
        network_simulator_header_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/network-simulator
    )

    target_link_libraries(
        network_simulator_header_tests
        PRIVATE
            SilKit::SilKit
    )

    add_test(
        NAME EthernetNetworkSimulatorHeaderTests
        COMMAND network_simulator_header_tests
    )

    add_executable(
        network_simulator_tests
        tests/network_simulator_tests.cpp
    )

    target_include_directories(
        network_simulator_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/network-simulator
    )

    target_link_libraries(
        network_simulator_tests
        PRIVATE
            SilKitSomeIp::NetworkSimulator
    )

    add_test(
        NAME EthernetNetworkSimulatorTests
        COMMAND network_simulator_tests
    )

    # ==================================================
# EngineECU Ethernet Test
# ==================================================

add_executable(
    EngineECU
    examples/EngineECU/main.cpp
)

target_include_directories(
    EngineECU
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/silkit
)

target_link_libraries(
    EngineECU
    PRIVATE
        SilKitSomeIp::Transport
        SilKitSomeIp::SilKitSomeIp
)
# ==================================================
# GatewayECU Ethernet Receiver
# ==================================================

add_executable(
    GatewayECU
    examples/GatewayECU/main.cpp
)

target_include_directories(
    GatewayECU
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/silkit
)

target_link_libraries(
    GatewayECU
    PRIVATE
        SilKitSomeIp::Transport
        SilKitSomeIp::SilKitSomeIp
)
# ==================================================
# Phase 1 Architecture Tests
# ==================================================

add_executable(
    architecture_tests
    tests/architecture_test.cpp
)

target_include_directories(
    architecture_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/api
        ${CMAKE_CURRENT_SOURCE_DIR}/src/silkit
)

target_link_libraries(
    architecture_tests
    PRIVATE
        SilKitSomeIp::SilKitSomeIp
)

add_test(
    NAME SomeIpArchitectureTests
    COMMAND architecture_tests
)

# ----------------------------------------------
# Phase 7 Request/Response Tests
# ----------------------------------------------

add_executable(
    request_response_tests
    tests/request_response_tests.cpp
)

target_include_directories(
    request_response_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/api
        ${CMAKE_CURRENT_SOURCE_DIR}/src/core
)

target_link_libraries(
    request_response_tests
    PRIVATE
        SilKitSomeIp::SilKitSomeIp
)

add_test(
    NAME SomeIpRequestResponseTests
    COMMAND request_response_tests
)

add_executable(
    sd_codec_tests
    tests/sd_codec_tests.cpp
)

target_include_directories(
    sd_codec_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/discovery
)

target_link_libraries(
    sd_codec_tests
    PRIVATE
        SilKitSomeIp::SilKitSomeIp
)

add_test(
    NAME SomeIpSdCodecTests
    COMMAND sd_codec_tests
)

endif()