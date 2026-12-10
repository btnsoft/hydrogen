cmake_minimum_required(VERSION 3.24)
project(HYDROGEN C CXX)

# Dependencies come from the system (Homebrew, apt, vcpkg...): no prebuilt binaries in the tree.
# HYDROGEN_SDL_SOURCE builds SDL from its source tree instead (Android does this).
find_package(Threads REQUIRED)
if (HYDROGEN_SDL_SOURCE)
	if (NOT TARGET SDL3::SDL3)
		set(SDL_SHARED ON CACHE BOOL "" FORCE)
		set(SDL_STATIC OFF CACHE BOOL "" FORCE)
		set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
		add_subdirectory(${HYDROGEN_SDL_SOURCE} SDL3)
	endif()
else()
	find_package(SDL3 REQUIRED CONFIG GLOBAL)
endif()

set(OXYGINE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/oxygine)
set(OXYGINE_SRC ${OXYGINE_ROOT}/src/oxygine)

set(FOLDERS oxygine oxygine/closure oxygine/core
	oxygine/core/gpu oxygine/dev_tools
	oxygine/math oxygine/actor oxygine/tween oxygine/pugixml oxygine/res
	oxygine/text_utils oxygine/utils oxygine/winnie_alloc oxygine/stb oxygine/json)

foreach(ITEM ${FOLDERS})
	# CONFIGURE_DEPENDS: a source file added later is picked up by existing build folders too
	file(GLOB FLS CONFIGURE_DEPENDS
		${OXYGINE_ROOT}/src/${ITEM}/*.cpp
		${OXYGINE_ROOT}/src/${ITEM}/*.c
		${OXYGINE_ROOT}/src/${ITEM}/*.h)
	set(SOURCES ${SOURCES} ${FLS})
	string(REPLACE / \\ SGROUP ${ITEM})
	source_group(${SGROUP} FILES ${FLS})
endforeach(ITEM)

set(OX_DEFINITIONS)

set(OXYGINE_INCLUDE_DIRS)

set(CORE_LIBS
	oxygine-framework
	SDL3::SDL3
	${CMAKE_THREAD_LIBS_INIT})

if (ANDROID)
	set(CORE_LIBS ${CORE_LIBS} log)
endif()

if (WIN32)
	set(CORE_LIBS ${CORE_LIBS} psapi)
	set(OX_DEFINITIONS ${OX_DEFINITIONS} -D_CRT_SECURE_NO_WARNINGS)
endif()

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OXYGINE_CXX_FLAGS}")

add_definitions(${OX_DEFINITIONS})
include_directories(${OXYGINE_SRC})
include_directories(${OXYGINE_INCLUDE_DIRS})
add_library(oxygine-framework STATIC ${SOURCES})
target_link_libraries(oxygine-framework PUBLIC SDL3::SDL3)
# C++20, passed on to everything that links the engine
target_compile_features(oxygine-framework PUBLIC cxx_std_20)
set_target_properties(oxygine-framework PROPERTIES CXX_EXTENSIONS OFF)
set(CMAKE_CXX_EXTENSIONS OFF PARENT_SCOPE)

# An application target: an executable, or on Android the libmain.so that SDLActivity loads.
function(hydrogen_add_app name)
	if (ANDROID)
		add_library(${name} SHARED ${ARGN})
		set_target_properties(${name} PROPERTIES OUTPUT_NAME main)
	else()
		add_executable(${name} ${ARGN})
	endif()
endfunction()

# Used by the example projects.
set(OXYGINE_CORE_LIBS ${CORE_LIBS} PARENT_SCOPE)
set(OXYGINE_DEFINITIONS ${OX_DEFINITIONS} PARENT_SCOPE)
set(OXYGINE_INCLUDE_DIRS ${OXYGINE_INCLUDE_DIRS} ${OXYGINE_ROOT}/src PARENT_SCOPE)
set(OXYGINE_CXX_FLAGS ${OXYGINE_CXX_FLAGS} PARENT_SCOPE)
