cmake_minimum_required(VERSION 3.24)
project(HYDROGEN C CXX)

# Dependencies come from the system (Homebrew, apt, vcpkg...): no prebuilt binaries in the tree.
find_package(Threads REQUIRED)
find_package(SDL3 REQUIRED CONFIG GLOBAL)

set(OXYGINE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/oxygine)
set(OXYGINE_SRC ${OXYGINE_ROOT}/src/oxygine)

set(FOLDERS oxygine oxygine/closure oxygine/core
	oxygine/core/gpu oxygine/dev_tools
	oxygine/math oxygine/actor oxygine/tween oxygine/pugixml oxygine/json oxygine/res
	oxygine/text_utils oxygine/utils oxygine/winnie_alloc oxygine/stb)

foreach(ITEM ${FOLDERS})
	file(GLOB FLS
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

if (APPLE)
	enable_language(OBJCXX)
	set(SOURCES ${SOURCES} ${OXYGINE_SRC}/core/ios/ios.mm)
	set(CORE_LIBS ${CORE_LIBS} "-framework Foundation" "-framework AppKit")
elseif (WIN32)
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

# Used by the example projects.
set(OXYGINE_CORE_LIBS ${CORE_LIBS} PARENT_SCOPE)
set(OXYGINE_DEFINITIONS ${OX_DEFINITIONS} PARENT_SCOPE)
set(OXYGINE_INCLUDE_DIRS ${OXYGINE_INCLUDE_DIRS} ${OXYGINE_ROOT}/src PARENT_SCOPE)
set(OXYGINE_CXX_FLAGS ${OXYGINE_CXX_FLAGS} PARENT_SCOPE)
