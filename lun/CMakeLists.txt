cmake_minimum_required(VERSION 3.15)
project(LUN_Tornado_Detection_System VERSION 2.5.1 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -DDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")

# Find threads package (required for std::thread)
find_package(Threads REQUIRED)

# Include directories
include_directories(
    ${PROJECT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/core
    ${PROJECT_SOURCE_DIR}/sensors
    ${PROJECT_SOURCE_DIR}/ai
)

# Source files
set(CORE_SOURCES
    core/lun_core.cpp
    core/lun_engine.cpp
)

set(SENSOR_SOURCES
    sensors/sensor_interface.cpp
)

set(AI_SOURCES
    ai/ai_predictor.cpp
)

set(MAIN_SOURCES
    cli/main.cpp
)

# Create executable
add_executable(lun_system
    ${CORE_SOURCES}
    ${SENSOR_SOURCES}
    ${AI_SOURCES}
    ${MAIN_SOURCES}
)

# Link libraries
target_link_libraries(lun_system
    Threads::Threads
    m  # Math library
)

# Create data directory
file(MAKE_DIRECTORY ${PROJECT_SOURCE_DIR}/data)

# Installation rules
install(TARGETS lun_system DESTINATION bin)
install(DIRECTORY data/ DESTINATION share/lun/data)

# Print configuration summary
message(STATUS "")
message(STATUS "=== LUN Tornado Detection System Configuration ===")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Install Prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "")
