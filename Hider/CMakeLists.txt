cmake_minimum_required(VERSION 3.16)

project(FindMyPiHider LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR
        "Hider-programmet skal bygges på Linux/Raspberry Pi."
    )
endif()


# ==========================================
# PATHS
# ==========================================

set(HIDER_DIR ${CMAKE_CURRENT_SOURCE_DIR})
set(ROOT_DIR ${HIDER_DIR}/..)
set(SERVER_DIR ${HIDER_DIR}/server)
set(UWB_DIR ${ROOT_DIR}/UWB)

set(LLHTTP_SRC
    ${SERVER_DIR}/external/llhttp/api.c
    ${SERVER_DIR}/external/llhttp/http.c
    ${SERVER_DIR}/external/llhttp/llhttp.c
)


# ==========================================
# FÆLLES SERVER-AFHÆNGIGHEDER
# ==========================================

add_library(serverDependencies INTERFACE)

target_include_directories(serverDependencies INTERFACE
    ${HIDER_DIR}
    ${HIDER_DIR}/inc

    ${SERVER_DIR}
    ${SERVER_DIR}/external
    ${SERVER_DIR}/external/restinio
    ${SERVER_DIR}/external/asio
    ${SERVER_DIR}/external/fmt
    ${SERVER_DIR}/external/json_dto
    ${SERVER_DIR}/external/llhttp
    ${SERVER_DIR}/external/expected-lite
    ${SERVER_DIR}/external/rapidjson

    ${UWB_DIR}
    ${UWB_DIR}/inc
)

target_compile_definitions(serverDependencies INTERFACE
    FMT_HEADER_ONLY
)

target_link_libraries(serverDependencies INTERFACE
    Threads::Threads
)


# ==========================================
# UWB
# Target: UWB
# ==========================================

add_library(UWB STATIC
    ${UWB_DIR}/src/SPIDriver.cpp
    ${UWB_DIR}/src/UWBDriver.cpp
    ${UWB_DIR}/src/UWBModule.cpp
    ${UWB_DIR}/src/UWBRanging.cpp
)

target_include_directories(UWB PUBLIC
    ${UWB_DIR}
    ${UWB_DIR}/inc
)

target_link_libraries(UWB PUBLIC
    Threads::Threads
)


# ==========================================
# GAME DATA
# Target: gameData
# ==========================================

add_library(gameData STATIC
    ${HIDER_DIR}/src/gameData.cpp
)

target_include_directories(gameData PUBLIC
    ${HIDER_DIR}
    ${HIDER_DIR}/inc
    ${UWB_DIR}/inc
)


# ==========================================
# GAME STATUS
# Target: gameStatus
# ==========================================

add_library(gameStatus STATIC
    ${HIDER_DIR}/src/gameStatus.cpp
)

target_include_directories(gameStatus PUBLIC
    ${HIDER_DIR}
    ${HIDER_DIR}/inc
)


# ==========================================
# HTTP- OG WEBSOCKET-SERVER
# Target: serverCore
# ==========================================

add_library(serverCore OBJECT
    ${SERVER_DIR}/server.cpp
    ${LLHTTP_SRC}
)

target_link_libraries(serverCore PUBLIC
    serverDependencies
    gameData
    gameStatus
)


# ==========================================
# HIDER CONTROLLER OG FOUND-KNAP
# Target: controller
# ==========================================

add_library(controller OBJECT
    ${HIDER_DIR}/src/gemmerController.cpp
    ${HIDER_DIR}/src/foundButton.cpp
)

target_link_libraries(controller PUBLIC
    serverDependencies
    gameData
    gameStatus
    UWB
)


# ==========================================
# HELE HIDER-PROGRAMMET
# Target: hider
# ==========================================

add_executable(hider
    ${HIDER_DIR}/src/main.cpp
)

target_link_libraries(hider PRIVATE
    controller
    serverCore
    serverDependencies
    gameData
    gameStatus
    UWB
    Threads::Threads
)


# ==========================================
# TESTS
# ==========================================

add_executable(testGameData
    ${HIDER_DIR}/modultest/testAfGameData.cpp
)

target_link_libraries(testGameData PRIVATE
    gameData
)


add_executable(testGameStatus
    ${HIDER_DIR}/modultest/testAfGameStatus.cpp
)

target_link_libraries(testGameStatus PRIVATE
    gameStatus
)


add_executable(testFoundButton
    ${HIDER_DIR}/modultest/testAfFoundButton.cpp
    ${HIDER_DIR}/src/foundButton.cpp
)

target_include_directories(testFoundButton PRIVATE
    ${HIDER_DIR}
    ${HIDER_DIR}/inc
)

target_link_libraries(testFoundButton PRIVATE
    Threads::Threads
)