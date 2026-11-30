cmake_minimum_required(VERSION 3.16)
project(MyProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- core library ----
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS src/*.cpp)

if(PROJECT_SOURCES)
    add_library(lang_core STATIC ${PROJECT_SOURCES})
    target_include_directories(lang_core PUBLIC include)
    if(MSVC)
        target_compile_options(lang_core PRIVATE /W4)
    else()
        target_compile_options(lang_core PRIVATE -Wall -Wextra -Wpedantic -Wno-missing-field-initializers)
    endif()
else()
    add_library(lang_core INTERFACE)
    target_include_directories(lang_core INTERFACE include)
endif()

# ---- executable ----
add_executable(compilator main.cpp)
target_link_libraries(compilator PRIVATE lang_core)

set_target_properties(compilator PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)
