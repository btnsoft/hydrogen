cmake_minimum_required(VERSION 3.24)
project(@NAME@)

# The engine: an installed SDK (prebuilt, nothing of the engine is compiled), a copy of its source,
# or the latest source from GitHub when that folder isn't there.
set(HYDROGEN_DIR "@HYDROGEN_DIR@" CACHE PATH "Folder of the hydrogen SDK or source")
if (EXISTS "${HYDROGEN_DIR}/lib/cmake/hydrogen/hydrogenConfig.cmake")
	find_package(hydrogen REQUIRED CONFIG PATHS "${HYDROGEN_DIR}" NO_DEFAULT_PATH)
elseif (EXISTS "${HYDROGEN_DIR}/CMakeLists.txt")
	add_subdirectory("${HYDROGEN_DIR}" hydrogen)
else()
	include(FetchContent)
	FetchContent_Declare(hydrogen GIT_REPOSITORY https://github.com/btnsoft/hydrogen.git GIT_TAG main GIT_SHALLOW TRUE)
	FetchContent_MakeAvailable(hydrogen)
endif()

hydrogen_add_app(@NAME@ src/main.cpp)
