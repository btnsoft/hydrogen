cmake_minimum_required(VERSION 3.24)
project(@NAME@)

# The engine: a local copy, or the latest from GitHub when that folder isn't there.
set(HYDROGEN_DIR "@HYDROGEN_DIR@" CACHE PATH "Folder of the hydrogen engine")
if (EXISTS "${HYDROGEN_DIR}/CMakeLists.txt")
	add_subdirectory("${HYDROGEN_DIR}" hydrogen)
else()
	include(FetchContent)
	FetchContent_Declare(hydrogen GIT_REPOSITORY https://github.com/btnsoft/hydrogen.git GIT_TAG main GIT_SHALLOW TRUE)
	FetchContent_MakeAvailable(hydrogen)
endif()

hydrogen_add_app(@NAME@ src/main.cpp)
