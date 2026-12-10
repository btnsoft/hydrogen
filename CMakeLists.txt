cmake_minimum_required(VERSION 3.16)
project(HYDROGEN C CXX)

# Dependencies come from the system (Homebrew, apt, vcpkg...): no prebuilt binaries in the tree.
find_package(OpenGL REQUIRED)
find_package(PNG REQUIRED)
find_package(JPEG REQUIRED)
find_package(ZLIB REQUIRED)
find_package(Threads REQUIRED)

find_path(SDL2_INCLUDE_DIR NAMES SDL2/SDL.h REQUIRED)
find_library(SDL2_LIBRARY SDL2 REQUIRED)
set(SDL2_INCLUDE_DIRS ${SDL2_INCLUDE_DIR}/SDL2)

set(OXYGINE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/oxygine)
set(OXYGINE_SRC ${OXYGINE_ROOT}/src/oxygine)

set(FOLDERS oxygine oxygine/closure oxygine/minizip oxygine/core
	oxygine/core/gl oxygine/dev_tools
	oxygine/math oxygine/actor oxygine/tween oxygine/pugixml oxygine/json oxygine/res
	oxygine/text_utils oxygine/utils oxygine/winnie_alloc)

foreach(ITEM ${FOLDERS})
	file(GLOB FLS
		${OXYGINE_ROOT}/src/${ITEM}/*.cpp
		${OXYGINE_ROOT}/src/${ITEM}/*.c
		${OXYGINE_ROOT}/src/${ITEM}/*.h)
	set(SOURCES ${SOURCES} ${FLS})
	string(REPLACE / \\ SGROUP ${ITEM})
	source_group(${SGROUP} FILES ${FLS})
endforeach(ITEM)

set(OX_DEFINITIONS -DOX_HAVE_LIBPNG -DOX_HAVE_LIBJPEG -DOX_NO_HTTP)

set(OXYGINE_INCLUDE_DIRS
	${SDL2_INCLUDE_DIRS}
	${PNG_INCLUDE_DIRS}
	${JPEG_INCLUDE_DIRS}
	${ZLIB_INCLUDE_DIRS})

set(CORE_LIBS
	oxygine-framework
	${OPENGL_LIBRARIES}
	${SDL2_LIBRARY}
	${PNG_LIBRARIES}
	${JPEG_LIBRARIES}
	${ZLIB_LIBRARIES}
	${CMAKE_THREAD_LIBS_INIT})

if (APPLE)
	enable_language(OBJCXX)
	set(SOURCES ${SOURCES} ${OXYGINE_SRC}/core/ios/ios.mm)
	set(CORE_LIBS ${CORE_LIBS} "-framework Foundation" "-framework AppKit")
elseif (WIN32)
	set(CORE_LIBS ${CORE_LIBS} psapi)
	set(OX_DEFINITIONS ${OX_DEFINITIONS} -D_CRT_SECURE_NO_WARNINGS)
endif()

if (NOT MSVC)
	set(OXYGINE_CXX_FLAGS "${OXYGINE_CXX_FLAGS} -std=c++11")
endif()

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OXYGINE_CXX_FLAGS}")

add_definitions(${OX_DEFINITIONS})
include_directories(${OXYGINE_SRC})
include_directories(${OXYGINE_INCLUDE_DIRS})
add_library(oxygine-framework STATIC ${SOURCES})

# Used by the example projects.
set(OXYGINE_CORE_LIBS ${CORE_LIBS} PARENT_SCOPE)
set(OXYGINE_DEFINITIONS ${OX_DEFINITIONS} PARENT_SCOPE)
set(OXYGINE_INCLUDE_DIRS ${OXYGINE_INCLUDE_DIRS} ${OXYGINE_ROOT}/src PARENT_SCOPE)
set(OXYGINE_CXX_FLAGS ${OXYGINE_CXX_FLAGS} PARENT_SCOPE)
