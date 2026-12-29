cmake_minimum_required(VERSION 3.21)
project(graviteam-tactics-modkit VERSION 1.4.1 LANGUAGES CXX)

if(NOT WIN32 OR MSVC)
	message(FATAL_ERROR "Build with MinGW-w64: cmake --preset mingw, or --preset mingw32 for the 32-bit games")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_SHARED_LIBRARY_PREFIX "")
add_compile_options(-Wall -Wextra -fno-exceptions -fno-rtti)
# no runtime DLLs: a mod must load in a game folder that has none of them
add_link_options(-static -Wl,--enable-stdcall-fixup)

# the loader takes the place of a system DLL that the game imports
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
	set(LOADER dinput8)
	set(LOCATE loader/code.cpp loader/locate.cpp)
	set_source_files_properties(loader/engine.cpp PROPERTIES COMPILE_DEFINITIONS "ENGINE_MAP=\"${CMAKE_SOURCE_DIR}/loader/engine.map\"" OBJECT_DEPENDS ${CMAKE_SOURCE_DIR}/loader/engine.map)
	# starts before the game's first thread and prevents a deadlock of Wine
	add_library(dbghelp SHARED loader/dbghelp.cpp)
	install(TARGETS dbghelp RUNTIME DESTINATION .)
else()
	set(LOADER x3daudio1_7)
	# the engine keeps the stack at 4 bytes, and its functions remove their own arguments
	add_compile_options(-msse2 -mfpmath=sse -mstackrealign --param=min-pagesize=0) # the last one: Windows' own header reads address 0x18 of a segment
endif()
add_library(${LOADER} SHARED loader/main.cpp loader/engine.cpp loader/console.cpp loader/input.cpp loader/game.cpp loader/inner.cpp loader/call32.cpp loader/draw.cpp loader/guard.cpp loader/menu.cpp loader/sight.cpp loader/status.cpp loader/status32.cpp ${LOCATE} loader/${LOADER}.def)
target_include_directories(${LOADER} PRIVATE include)
target_compile_definitions(${LOADER} PRIVATE GTM_VERSION="${PROJECT_VERSION}")

# a mod is one DLL that includes gtmod.h; the example is built, not installed
add_library(example SHARED mods/example/example.cpp)
target_include_directories(example PRIVATE include)

# cmake --install build --prefix "<game folder>"
install(TARGETS ${LOADER} RUNTIME DESTINATION .)
