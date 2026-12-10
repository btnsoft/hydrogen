cmake_minimum_required(VERSION 3.24)
project(HYDROGEN VERSION 0.1.0 LANGUAGES C CXX)

# Dependencies come from the system (Homebrew, apt, vcpkg...): no prebuilt binaries in the tree.
# HYDROGEN_SDL_SOURCE builds SDL from its source tree instead (Android does this).
find_package(Threads REQUIRED)
if (HYDROGEN_SDL_SOURCE)
	if (NOT TARGET SDL3::SDL3)
		set(SDL_SHARED ON CACHE BOOL "" FORCE)
		set(SDL_STATIC OFF CACHE BOOL "" FORCE)
		set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
		if (PROJECT_IS_TOP_LEVEL)
			# an SDK package carries its SDL, in lib/cmake/SDL3 on every platform
			set(SDL_INSTALL ON CACHE BOOL "" FORCE)
			set(SDL_INSTALL_CPACK OFF CACHE BOOL "" FORCE)
			set(SDL_INSTALL_CMAKEDIR_ROOT lib/cmake/SDL3 CACHE STRING "" FORCE)
		endif()
		add_subdirectory(${HYDROGEN_SDL_SOURCE} SDL3)
	endif()
else()
	find_package(SDL3 REQUIRED CONFIG GLOBAL)
endif()

set(HYDROGEN_ENGINE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/engine)
set(HYDROGEN_SRC ${HYDROGEN_ENGINE_DIR}/src/hydrogen)

set(FOLDERS hydrogen hydrogen/closure hydrogen/core
	hydrogen/core/gpu hydrogen/dev_tools
	hydrogen/math hydrogen/actor hydrogen/tween hydrogen/res
	hydrogen/text_utils hydrogen/utils hydrogen/stb hydrogen/json hydrogen/sound)

foreach(ITEM ${FOLDERS})
	# CONFIGURE_DEPENDS: a source file added later is picked up by existing build folders too
	file(GLOB FLS CONFIGURE_DEPENDS
		${HYDROGEN_ENGINE_DIR}/src/${ITEM}/*.cpp
		${HYDROGEN_ENGINE_DIR}/src/${ITEM}/*.c
		${HYDROGEN_ENGINE_DIR}/src/${ITEM}/*.h)
	set(SOURCES ${SOURCES} ${FLS})
	string(REPLACE / \\ SGROUP ${ITEM})
	source_group(${SGROUP} FILES ${FLS})
endforeach(ITEM)

add_library(hydrogen-engine STATIC ${SOURCES})
add_library(hydrogen::engine ALIAS hydrogen-engine)
set_target_properties(hydrogen-engine PROPERTIES EXPORT_NAME engine)
# apps include "hydrogen.h" and "hydrogen/..."; the engine's own sources also include by path inside hydrogen/
target_include_directories(hydrogen-engine
	PUBLIC $<BUILD_INTERFACE:${HYDROGEN_ENGINE_DIR}/src> $<INSTALL_INTERFACE:include>
	PRIVATE ${HYDROGEN_SRC})
# SDL3: in the installed package, hydrogenConfig.cmake adds it
target_link_libraries(hydrogen-engine PUBLIC $<BUILD_INTERFACE:SDL3::SDL3> Threads::Threads)
if (ANDROID)
	target_link_libraries(hydrogen-engine PUBLIC log)
endif()
if (WIN32)
	target_link_libraries(hydrogen-engine PUBLIC psapi)
	target_compile_definitions(hydrogen-engine PUBLIC _CRT_SECURE_NO_WARNINGS)
endif()

# sound (miniaudio): Apple frameworks are linked rather than loaded at run time
if (APPLE)
	target_link_libraries(hydrogen-engine PUBLIC "-framework CoreFoundation" "-framework CoreAudio" "-framework AudioToolbox")
	if (IOS)
		target_link_libraries(hydrogen-engine PUBLIC "-framework AVFoundation")
		# miniaudio sets up the audio session in Objective-C
		set_source_files_properties(${HYDROGEN_SRC}/sound/miniaudio.c PROPERTIES COMPILE_FLAGS "-x objective-c")
	endif()
elseif (UNIX)
	target_link_libraries(hydrogen-engine PUBLIC ${CMAKE_DL_LIBS} m)
endif()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/HydrogenApp.cmake)
hydrogen_dxil(hydrogen-engine ${SOURCES})
# C++20, passed on to everything that links the engine
target_compile_features(hydrogen-engine PUBLIC cxx_std_20)
set_target_properties(hydrogen-engine PROPERTIES CXX_EXTENSIONS OFF)
if (NOT PROJECT_IS_TOP_LEVEL)
	set(CMAKE_CXX_EXTENSIONS OFF PARENT_SCOPE)
endif()

# The command line tool (tools/hydrogen): built on demand, by the build steps that use it or with
# `cmake --build <dir> --target hydrogen`.
if (NOT ANDROID AND NOT IOS AND NOT TARGET hydrogen)
	# the shader compilers, built only with the tool: downloaded once into tools/hydrogen/third_party
	function(hydrogen_fetch name url sha256)
		set(dir ${CMAKE_CURRENT_SOURCE_DIR}/tools/hydrogen/third_party)
		if (NOT EXISTS ${dir}/${name}/CMakeLists.txt)
			message(STATUS "Downloading ${name}")
			file(DOWNLOAD ${url} ${dir}/${name}.tar.gz EXPECTED_HASH SHA256=${sha256} STATUS st)
			list(GET st 0 code)
			if (NOT code EQUAL 0)
				message(FATAL_ERROR "can't download ${url}: ${st}")
			endif()
			file(ARCHIVE_EXTRACT INPUT ${dir}/${name}.tar.gz DESTINATION ${dir}/${name}.tmp)
			file(GLOB top ${dir}/${name}.tmp/*)
			file(RENAME ${top} ${dir}/${name})
			file(REMOVE_RECURSE ${dir}/${name}.tmp ${dir}/${name}.tar.gz)
		endif()
		set(${name}_SOURCE ${dir}/${name} PARENT_SCOPE)
	endfunction()
	hydrogen_fetch(glslang-16.7.0
		https://github.com/KhronosGroup/glslang/archive/refs/tags/16.7.0.tar.gz
		68b6beb0d4575fdac61b0530a46a427993543124f751fd08954048b4bf6ec04e)
	hydrogen_fetch(SPIRV-Cross-1.4.363.0
		https://github.com/KhronosGroup/SPIRV-Cross/archive/refs/tags/vulkan-sdk-1.4.363.0.tar.gz
		f708982e88b763ef5b0394ed468fc2c3628f68cdab89f2e7a946cd628c04e721)

	set(_shared ${BUILD_SHARED_LIBS})
	set(BUILD_SHARED_LIBS OFF)
	set(ENABLE_OPT OFF CACHE BOOL "" FORCE)
	set(ENABLE_SPIRV_TOOLS OFF CACHE BOOL "" FORCE)
	set(ENABLE_GLSLANG_BINARIES OFF CACHE BOOL "" FORCE)
	set(ENABLE_HLSL OFF CACHE BOOL "" FORCE)
	set(GLSLANG_TESTS OFF CACHE BOOL "" FORCE)
	set(GLSLANG_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
	set(SPIRV_CROSS_CLI OFF CACHE BOOL "" FORCE)
	set(SPIRV_CROSS_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
	set(SPIRV_CROSS_SHARED OFF CACHE BOOL "" FORCE)
	set(SPIRV_CROSS_STATIC ON CACHE BOOL "" FORCE)
	set(SPIRV_CROSS_ENABLE_C_API OFF CACHE BOOL "" FORCE)
	set(SPIRV_CROSS_ENABLE_CPP OFF CACHE BOOL "" FORCE)
	set(SPIRV_CROSS_ENABLE_UTIL OFF CACHE BOOL "" FORCE)
	set(SPIRV_CROSS_SKIP_INSTALL ON CACHE BOOL "" FORCE)
	add_subdirectory(${glslang-16.7.0_SOURCE} glslang EXCLUDE_FROM_ALL)
	add_subdirectory(${SPIRV-Cross-1.4.363.0_SOURCE} spirv-cross EXCLUDE_FROM_ALL)
	set(BUILD_SHARED_LIBS ${_shared})

	# built with everything when the engine is the top project (an SDK), else on demand
	if (PROJECT_IS_TOP_LEVEL)
		set(_tool_all)
	else()
		set(_tool_all EXCLUDE_FROM_ALL)
	endif()
	add_executable(hydrogen ${_tool_all} ${CMAKE_CURRENT_SOURCE_DIR}/tools/hydrogen/main.cpp ${CMAKE_CURRENT_SOURCE_DIR}/tools/hydrogen/shaders.cpp)
	target_link_libraries(hydrogen PRIVATE hydrogen-engine glslang glslang-default-resource-limits
		spirv-cross-msl spirv-cross-hlsl spirv-cross-glsl spirv-cross-core)
	target_compile_definitions(hydrogen PRIVATE HYDROGEN_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
	target_include_directories(hydrogen PRIVATE ${HYDROGEN_SRC}/..)
	# `cmake --build <dir> --target hydrogen_system_data` rebuilds the data compiled into the engine
	# (debug panel images and fonts) and into the Demo, from engine/system_data*/original
	set(_sd ${CMAKE_CURRENT_SOURCE_DIR}/engine)
	add_custom_target(hydrogen_system_data
		COMMAND ${CMAKE_COMMAND} -DHYDROGEN=$<TARGET_FILE:hydrogen> -DSOURCE=${_sd}/system_data/original
			-DDATA=${CMAKE_CURRENT_BINARY_DIR}/system_data -DLIST=system/res.json -DREMOVE=system/anims
			-DOUTPUT=${_sd}/src/hydrogen/core/system_data.cpp -DSYMBOL=system -DINCLUDE=MemoryFileSystem.h
			-P ${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_data.cmake
		COMMAND ${CMAKE_COMMAND} -DHYDROGEN=$<TARGET_FILE:hydrogen> -DSOURCE=${_sd}/system_data_demo/original
			-DDATA=${CMAKE_CURRENT_BINARY_DIR}/system_data_demo -DLIST=sys_demo/res.json -DREMOVE=sys_demo/anims
			-DOUTPUT=${CMAKE_CURRENT_SOURCE_DIR}/examples/Demo/src/demo_data.cpp -DSYMBOL=demo
			-P ${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_data.cmake
		DEPENDS hydrogen VERBATIM)

	# `cmake --build <dir> --target hydrogen_shaders` recompiles the engine's shaders
	add_custom_target(hydrogen_shaders
		COMMAND hydrogen shaders ${CMAKE_CURRENT_SOURCE_DIR}/engine/shaders/shaders.json
		DEPENDS hydrogen VERBATIM)

	if (WIN32)
		add_custom_command(TARGET hydrogen POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:hydrogen>)
	endif()
endif()

# Every example in one build, the engine and SDL compiled once: -DHYDROGEN_BUILD_EXAMPLES=ON.
# Each example's binary is in <build>/examples/<example>/.
option(HYDROGEN_BUILD_EXAMPLES "Build the examples" OFF)
if (HYDROGEN_BUILD_EXAMPLES)
	foreach(ex HelloWorld Match3 Demo DemoBox2D Game/part1 Game/part2 Game/part3 Game/part4 Game/part5)
		add_subdirectory(examples/${ex}/proj.cmake examples/${ex})
	endforeach()
endif()

# An SDK package: `cmake -S . -B build/sdk -DHYDROGEN_SDL_SOURCE=<SDL>`, build, then
# `cmake --install build/sdk --prefix <folder>`. Games use it with find_package(hydrogen).
option(HYDROGEN_INSTALL "Install rules for an SDK package" ${PROJECT_IS_TOP_LEVEL})
if (HYDROGEN_INSTALL AND NOT ANDROID AND NOT IOS)
	include(CMakePackageConfigHelpers)
	install(TARGETS hydrogen-engine EXPORT hydrogenTargets ARCHIVE DESTINATION lib)
	install(DIRECTORY ${HYDROGEN_ENGINE_DIR}/src/ DESTINATION include
		FILES_MATCHING PATTERN "*.h" PATTERN "third_party" EXCLUDE PATTERN "*_hlsl" EXCLUDE)
	install(EXPORT hydrogenTargets NAMESPACE hydrogen:: DESTINATION lib/cmake/hydrogen)
	configure_file(cmake/hydrogenConfig.cmake.in ${CMAKE_CURRENT_BINARY_DIR}/hydrogenConfig.cmake @ONLY)
	write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/hydrogenConfigVersion.cmake COMPATIBILITY SameMinorVersion)
	install(FILES ${CMAKE_CURRENT_BINARY_DIR}/hydrogenConfig.cmake ${CMAKE_CURRENT_BINARY_DIR}/hydrogenConfigVersion.cmake
		cmake/HydrogenApp.cmake DESTINATION lib/cmake/hydrogen)
	# the tool finds the package's SDL in ../lib (on Windows SDL3.dll is installed next to it)
	if (APPLE)
		set_target_properties(hydrogen PROPERTIES INSTALL_RPATH "@executable_path/../lib")
	elseif (UNIX)
		set_target_properties(hydrogen PROPERTIES INSTALL_RPATH "$ORIGIN/../lib")
	endif()
	install(TARGETS hydrogen RUNTIME DESTINATION bin)
	# what `hydrogen new` starts a project from
	install(DIRECTORY tools/hydrogen/template/ DESTINATION share/hydrogen/template)
	install(DIRECTORY examples/HelloWorld/data/images examples/HelloWorld/data/fonts DESTINATION share/hydrogen/template/data)
	install(FILES schema/res.schema.json license.txt DESTINATION share/hydrogen)
endif()
