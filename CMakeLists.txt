cmake_minimum_required(VERSION 3.20)

project(systemStar VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(SYSTEMSTAR_BUILD_TESTS "Build systemStar tests" ON)
option(SYSTEMSTAR_BUILD_TOOLS "Build systemStar command-line tools" OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(CPP_HTTPLIB REQUIRED IMPORTED_TARGET cpp-httplib>=0.14)
find_package(nlohmann_json 3.11 CONFIG REQUIRED)
find_package(SQLite3 REQUIRED)

file(GLOB_RECURSE SYSTEMSTAR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/backend/*.cpp"
)

add_executable(systemStar ${SYSTEMSTAR_SOURCES})

target_include_directories(systemStar PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/backend"
)

target_link_libraries(systemStar PRIVATE
    PkgConfig::CPP_HTTPLIB
    nlohmann_json::nlohmann_json
    SQLite::SQLite3
)

if(MSVC)
    target_compile_options(systemStar PRIVATE /W4 /permissive-)
else()
    target_compile_options(systemStar PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(SYSTEMSTAR_BUILD_TESTS)
    enable_testing()

    add_executable(test_packet_position
        tests/test_packet_position.cpp
        backend/network/Packet.cpp
        backend/models/Position.cpp
    )

    target_include_directories(test_packet_position PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/backend"
    )

    if(MSVC)
        target_compile_options(test_packet_position PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_packet_position PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(
        NAME test_packet_position
        COMMAND test_packet_position
    )

    add_executable(test_logger
        tests/test_logger.cpp
        backend/utils/Logger.cpp
    )

    target_include_directories(test_logger PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/backend"
    )

    if(MSVC)
        target_compile_options(test_logger PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_logger PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(
        NAME test_logger
        COMMAND test_logger
    )

    add_executable(test_bootstrap
        tests/test_bootstrap.cpp
        backend/core/Bootstrap.cpp
        backend/utils/Config.cpp
        backend/utils/Logger.cpp
    )

    target_include_directories(test_bootstrap PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/backend"
    )

    if(MSVC)
        target_compile_options(test_bootstrap PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_bootstrap PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(
        NAME test_bootstrap
        COMMAND test_bootstrap
    )

    add_executable(test_application
        tests/test_application.cpp
        backend/core/Application.cpp
    )

    target_include_directories(test_application PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/backend"
    )

    if(MSVC)
        target_compile_options(test_application PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_application PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(
        NAME test_application
        COMMAND test_application
    )

    add_executable(test_config
        tests/test_config.cpp
        backend/utils/Config.cpp
    )

    target_include_directories(test_config PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/backend"
    )

    if(MSVC)
        target_compile_options(test_config PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_config PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(
        NAME test_config
        COMMAND test_config
    )

    add_executable(test_socket
        tests/test_socket.cpp
        backend/network/Socket.cpp
    )

    target_include_directories(test_socket PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/backend"
    )

    if(MSVC)
        target_compile_options(test_socket PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_socket PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(
        NAME test_socket
        COMMAND test_socket
    )


    add_executable(test_tcp_server
    tests/test_tcp_server.cpp
    backend/network/Socket.cpp
    backend/network/TCPServer.cpp
    )

    target_include_directories(test_tcp_server PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/backend"
    )

   if(MSVC)
    target_compile_options(test_tcp_server PRIVATE /W4 /permissive-)
   else()
    target_compile_options(test_tcp_server PRIVATE -Wall -Wextra -Wpedantic)
   endif()

   add_test(
    NAME test_tcp_server
    COMMAND test_tcp_server
)

    add_executable(test_session
        tests/test_session.cpp
        backend/network/Socket.cpp
        backend/network/TCPServer.cpp
        backend/network/Session.cpp
    )

    target_include_directories(test_session PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/backend"
    )

    if(MSVC)
        target_compile_options(test_session PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_session PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(
        NAME test_session
        COMMAND test_session
    )

    add_executable(test_connection_manager
        tests/test_connection_manager.cpp
        backend/network/Socket.cpp
        backend/network/TCPServer.cpp
        backend/network/Session.cpp
        backend/network/ConnectionManager.cpp
    )

    target_include_directories(test_connection_manager PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/backend"
    )

    if(MSVC)
        target_compile_options(test_connection_manager PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_connection_manager PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(
        NAME test_connection_manager
        COMMAND test_connection_manager
    )

    add_executable(test_packet_buffer
        tests/test_packet_buffer.cpp
        backend/network/PacketBuffer.cpp
    )

    target_include_directories(test_packet_buffer PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/backend"
    )

    if(MSVC)
        target_compile_options(test_packet_buffer PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_packet_buffer PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(
        NAME test_packet_buffer
        COMMAND test_packet_buffer
    )

    add_executable(test_mobile_api
        tests/test_mobile_api.cpp
        backend/api/ApiServer.cpp
        backend/repositories/PositionRepository.cpp
    )

    target_include_directories(test_mobile_api PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/backend"
    )

    target_link_libraries(test_mobile_api PRIVATE
        PkgConfig::CPP_HTTPLIB
        nlohmann_json::nlohmann_json
        SQLite::SQLite3
    )

    if(MSVC)
        target_compile_options(test_mobile_api PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_mobile_api PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(
        NAME test_mobile_api
        COMMAND test_mobile_api
    )
endif()

message(STATUS "systemStar ${PROJECT_VERSION}")
message(STATUS "Build tests: ${SYSTEMSTAR_BUILD_TESTS}")
message(STATUS "Build tools: ${SYSTEMSTAR_BUILD_TOOLS}")
