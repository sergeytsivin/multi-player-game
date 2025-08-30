cmake_minimum_required(VERSION 3.10)
project(SpaceAdventure VERSION 1.0)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directories
include_directories(${PROJECT_SOURCE_DIR}/include)

# Find SFML
find_package(SFML 3.0 COMPONENTS Graphics Window System REQUIRED)

# Platform-specific settings
if(WIN32)
    # Windows-specific settings
    add_definitions(-D_WIN32_WINNT=0x0601)
    set(PLATFORM_LIBS ws2_32)
elseif(APPLE)
    # macOS-specific settings
    set(PLATFORM_LIBS "")
else()
    # Linux-specific settings
    set(PLATFORM_LIBS "")
endif()

# Source files
file(GLOB_RECURSE SOURCES "src/*.cpp")

# Create executable
add_executable(SpaceAdventure ${SOURCES})

# Link SFML libraries using imported targets
target_link_libraries(SpaceAdventure PRIVATE ${PLATFORM_LIBS} SFML::Graphics SFML::Window SFML::System)

# Add SFML include directory explicitly if needed
include_directories("/opt/homebrew/Cellar/sfml/3.0.1/include")

# Copy assets to build directory
file(COPY ${CMAKE_SOURCE_DIR}/assets DESTINATION ${CMAKE_BINARY_DIR})