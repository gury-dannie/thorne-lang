cmake_minimum_required(VERSION 3.16)
project(MyProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- shared ----
add_library(shared INTERFACE)
target_include_directories(shared INTERFACE shared/include)

# ---- main project library ----
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS src/*.cpp)

if(PROJECT_SOURCES)
    add_library(lib STATIC ${PROJECT_SOURCES})
    target_include_directories(lib PUBLIC include)
    target_link_libraries(lib PUBLIC shared)
else()
    add_library(lib INTERFACE)
    target_include_directories(lib INTERFACE include)
    target_link_libraries(lib INTERFACE shared)
endif()

# ---- executable ----
add_executable(compilator main.cpp)
target_link_libraries(compilator PRIVATE lib)

set_target_properties(compilator PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)