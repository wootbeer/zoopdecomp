cmake_minimum_required(VERSION 3.16)
project(Zoop C)

# Zoop -- PC build of the decompiled game.
#
#   cmake -S . -B build
#   cmake --build build --config Release
#
# SDL2 is used from the system if CMake can find it, otherwise it is
# downloaded and built statically. The game files are NOT part of the build:
# players use their own copy of Zoop.

set(CMAKE_C_STANDARD 99)

option(ZOOP_FETCH_SDL2 "Download and build SDL2 if it isn't found" ON)
option(ZOOP_STATIC_SDL2 "Always build SDL2 from source and link it in (for release builds)" OFF)
if(ANDROID)
	# android/ builds this through Gradle: the game is libmain.so, loaded by SDL's Java activity
	set(ZOOP_STATIC_SDL2 ON)
endif()

if(NOT ZOOP_STATIC_SDL2)
	find_package(SDL2 CONFIG QUIET)
endif()
if(ZOOP_STATIC_SDL2 OR (NOT SDL2_FOUND AND ZOOP_FETCH_SDL2))
	message(STATUS "SDL2 not found, fetching release-2.32.10")
	include(FetchContent)
	set(SDL_SHARED OFF CACHE BOOL "" FORCE)
	set(SDL_STATIC ON CACHE BOOL "" FORCE)
	set(SDL_TEST OFF CACHE BOOL "" FORCE)
	FetchContent_Declare(SDL2
		GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
		GIT_TAG release-2.32.10
		GIT_SHALLOW TRUE)
	FetchContent_MakeAvailable(SDL2)
endif()

# The game. src/game is the port's copy of the decompiled game, free to change
# for modern features; decomp/src is the decompilation as it is, which matches
# the original program and is kept for reference. ZOOP_ORIGINAL builds that.
option(ZOOP_ORIGINAL "Build the untouched decompilation (decomp/src) instead of src/game" OFF)
if(ZOOP_ORIGINAL)
	set(GAME_DIR decomp/src)
else()
	set(GAME_DIR src/game)
endif()
file(GLOB GAME_SOURCES CONFIGURE_DEPENDS ${GAME_DIR}/*.c)

# The platform: SDL2, the AIL replacement, OPL3 emulation, DOS compatibility
set(SYS_SOURCES
	src/sys/plat_sdl.c
	src/sys/ail.c
	src/sys/opl3.c)
file(GLOB PORT_SOURCES CONFIGURE_DEPENDS src/port/*.c)

if(ANDROID)
	add_library(zoop SHARED ${GAME_SOURCES} ${PORT_SOURCES} ${SYS_SOURCES})
	# SDL's Android controller support is C++, so link with the C++ runtime
	enable_language(CXX)
	set_target_properties(zoop PROPERTIES OUTPUT_NAME main LINKER_LANGUAGE CXX)
else()
	add_executable(zoop WIN32 ${GAME_SOURCES} ${PORT_SOURCES} ${SYS_SOURCES})
endif()
target_include_directories(zoop PRIVATE src/port src/sys ${GAME_DIR})
target_compile_definitions(zoop PRIVATE ZOOP_PORT)

if(MSVC)
	# char is unsigned under Watcom
	target_compile_options(zoop PRIVATE /J /W3 /wd4244 /wd4245 /wd4305 /wd4996 /wd4267)
	target_compile_definitions(zoop PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
	# unsigned chars and wrapping ints, as on the original compiler
	target_compile_options(zoop PRIVATE -funsigned-char -fwrapv -fno-strict-aliasing
		-Wall -Wno-parentheses -Wno-unused -Wno-sign-compare -Wno-char-subscripts
		-Wno-pointer-sign -Wno-misleading-indentation)
	target_link_libraries(zoop PRIVATE m)
endif()

if(MINGW)
	target_link_options(zoop PRIVATE -static-libgcc -static)
elseif(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
	# only needs the system C library, so it runs on other distros and the Steam Deck
	target_link_options(zoop PRIVATE -static-libgcc)
endif()

if(TARGET SDL2::SDL2main)
	target_link_libraries(zoop PRIVATE SDL2::SDL2main)
endif()
if(TARGET SDL2::SDL2-static AND NOT TARGET SDL2::SDL2)
	target_link_libraries(zoop PRIVATE SDL2::SDL2-static)
else()
	target_link_libraries(zoop PRIVATE SDL2::SDL2)
endif()
