cmake_minimum_required(VERSION 3.10)
project(geocoder)

set(CMAKE_CXX_STANDARD 17)

# --- Library Discovery ---

# Add homebrew paths ONLY if they exist (for macOS development)
if(EXISTS "/opt/homebrew/include")
    include_directories("/opt/homebrew/include")
    link_directories("/opt/homebrew/lib")
endif()

# Standard Package Discovery (Works on Ubuntu and Mac)
find_package(ZLIB REQUIRED)
find_package(EXPAT REQUIRED)
find_package(Threads REQUIRED)

# Try to find nlohmann_json and httplib (if installed via package manager)
find_package(nlohmann_json QUIET)
find_package(cpp-httplib QUIET)

# --- Executables ---

# 1. CLI Tool
add_executable(geocoder main.cpp parser/osm_parser.cpp)
target_link_libraries(geocoder ZLIB::ZLIB EXPAT::EXPAT Threads::Threads)

# 2. Web Server
add_executable(server server.cpp parser/osm_parser.cpp)
target_link_libraries(server ZLIB::ZLIB EXPAT::EXPAT Threads::Threads)
