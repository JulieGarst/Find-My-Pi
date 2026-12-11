cmake_minimum_required(VERSION 3.16)

project(FindMyPiSeeker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR
        "Seeker-programmet skal bygges på Linux/Raspberry Pi, fordi UWB bruger Linux SPI."
    )
endif()


# ==========================================
# PATHS
# ==========================================

set(ROOT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)


# ==========================================
# UWB
# Target: UWB
# ==========================================

add_library(UWB STATIC
    ${ROOT_DIR}/UWB/src/SPIDriver.cpp
    ${ROOT_DIR}/UWB/src/UWBDriver.cpp
    ${ROOT_DIR}/UWB/src/UWBModule.cpp
    ${ROOT_DIR}/UWB/src/UWBRanging.cpp
)

target_include_directories(UWB PUBLIC
    ${ROOT_DIR}/UWB
    ${ROOT_DIR}/UWB/inc
)

target_link_libraries(UWB PUBLIC
    Threads::Threads
)


# ==========================================
# GAME SESSION
# Target: gameSession
# ==========================================

add_library(gameSession STATIC
    src/game_session.cpp
)

target_include_directories(gameSession PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)


# ==========================================
# CLIENT / HTTP / WEBSOCKET-PROXY
# Target: client
# ==========================================

add_library(client STATIC
    client/client.cpp
)

target_include_directories(client PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/client
)

target_link_libraries(client PUBLIC
    Threads::Threads
)


# ==========================================
# SØGER CONTROLLER
# Target: controller
# ==========================================

add_library(controller STATIC
    src/soegerController.cpp
)

target_include_directories(controller PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/client
    ${ROOT_DIR}/UWB/inc
)

target_link_libraries(controller PUBLIC
    gameSession
    client
    UWB
    Threads::Threads
)


# ==========================================
# HELE SØGER-PROGRAMMET
# Target: seeker
# ==========================================

add_executable(seeker
    src/main.cpp
)

target_link_libraries(seeker PRIVATE
    controller
)


# ==========================================
# TESTS
# ==========================================

add_executable(testGameSession
    modultest/testAfGameSession.cpp
)

target_link_libraries(testGameSession PRIVATE
    gameSession
)