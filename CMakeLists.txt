cmake_minimum_required(VERSION 3.21)
project(graviteam-tactics-modkit VERSION 1.2.0 LANGUAGES CXX)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR MSVC)
	message(FATAL_ERROR "Build with MinGW-w64 for 64-bit Windows: cmake --preset mingw")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_SHARED_LIBRARY_PREFIX "")
add_compile_options(-Wall -Wextra -fno-exceptions -fno-rtti)
# no runtime DLLs: a mod must load in a game folder that has none of them
add_link_options(-static -Wl,--enable-stdcall-fixup)

add_library(dinput8 SHARED loader/main.cpp loader/engine.cpp loader/console.cpp loader/input.cpp loader/game.cpp loader/draw.cpp loader/guard.cpp loader/menu.cpp loader/sight.cpp loader/status.cpp loader/dinput8.def)
target_include_directories(dinput8 PRIVATE include)
target_compile_definitions(dinput8 PRIVATE GTM_VERSION="${PROJECT_VERSION}")

# starts before the game's first thread and prevents a deadlock of Wine
add_library(dbghelp SHARED loader/dbghelp.cpp)

# a mod is one DLL that includes gtmod.h; the example is built, not installed
add_library(example SHARED mods/example/example.cpp)
target_include_directories(example PRIVATE include)

# cmake --install build --prefix "<game folder>"
install(TARGETS dinput8 dbghelp RUNTIME DESTINATION .)
