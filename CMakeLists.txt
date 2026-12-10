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

set(HYDROGEN_ENGINE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/engine)
set(HYDROGEN_SRC ${HYDROGEN_ENGINE_DIR}/src/hydrogen)

set(FOLDERS hydrogen hydrogen/closure hydrogen/core
	hydrogen/core/gpu hydrogen/dev_tools
	hydrogen/math hydrogen/actor hydrogen/tween hydrogen/res
	hydrogen/text_utils hydrogen/utils hydrogen/winnie_alloc hydrogen/stb hydrogen/json hydrogen/sound)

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

set(HY_DEFINITIONS)

set(HYDROGEN_INCLUDE_DIRS)

set(CORE_LIBS
	hydrogen-engine
	SDL3::SDL3
	${CMAKE_THREAD_LIBS_INIT})

if (ANDROID)
	set(CORE_LIBS ${CORE_LIBS} log)
endif()

if (WIN32)
	set(CORE_LIBS ${CORE_LIBS} psapi)
	set(HY_DEFINITIONS ${HY_DEFINITIONS} -D_CRT_SECURE_NO_WARNINGS)
endif()

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${HYDROGEN_CXX_FLAGS}")

add_definitions(${HY_DEFINITIONS})
include_directories(${HYDROGEN_SRC})
include_directories(${HYDROGEN_INCLUDE_DIRS})
add_library(hydrogen-engine STATIC ${SOURCES})
target_link_libraries(hydrogen-engine PUBLIC SDL3::SDL3)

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

# Direct3D 12 on Windows: the HLSL that `hydrogen shaders` writes next to each generated
# <name>_shaders.cpp (in <name>_shaders_hlsl/) is compiled to DXIL with dxc from the Windows SDK.
# Without dxc the build still works and runs on Vulkan.
if (WIN32)
	find_program(HYDROGEN_DXC dxc HINTS "$ENV{WindowsSdkVerBinPath}/x64")
	if (NOT HYDROGEN_DXC)
		message(STATUS "dxc not found: Direct3D 12 shaders are left out, Windows builds use Vulkan")
	endif()
endif()

# target: compile the HLSL of every generated shader source it has (sources: the target's sources)
function(hydrogen_dxil target)
	if (NOT WIN32 OR NOT HYDROGEN_DXC)
		return()
	endif()
	set(outdir ${CMAKE_CURRENT_BINARY_DIR}/${target}_dxil)
	set(headers)
	foreach(src ${ARGN})
		get_filename_component(src ${src} ABSOLUTE)
		if (NOT src MATCHES "_shaders\\.cpp$")
			continue()
		endif()
		string(REGEX REPLACE "\\.cpp$" "_hlsl" dir ${src})
		file(GLOB hlsl CONFIGURE_DEPENDS ${dir}/*.hlsl)
		foreach(f ${hlsl})
			get_filename_component(n ${f} NAME_WE)
			if (n MATCHES "_vs$")
				set(profile vs_6_0)
			else()
				set(profile ps_6_0)
			endif()
			add_custom_command(OUTPUT ${outdir}/${n}.h
				COMMAND ${HYDROGEN_DXC} -nologo -T ${profile} -E main -Vn ${n} -Fh ${outdir}/${n}.h ${f}
				DEPENDS ${f} VERBATIM)
			list(APPEND headers ${outdir}/${n}.h)
		endforeach()
	endforeach()
	if (headers)
		file(MAKE_DIRECTORY ${outdir})
		target_sources(${target} PRIVATE ${headers})
		target_include_directories(${target} PRIVATE ${outdir})
		target_compile_definitions(${target} PRIVATE HYDROGEN_DXIL)
	endif()
endfunction()

hydrogen_dxil(hydrogen-engine ${SOURCES})
# C++20, passed on to everything that links the engine
target_compile_features(hydrogen-engine PUBLIC cxx_std_20)
set_target_properties(hydrogen-engine PROPERTIES CXX_EXTENSIONS OFF)
set(CMAKE_CXX_EXTENSIONS OFF PARENT_SCOPE)

# An application target: an executable, or on Android the libmain.so that SDLActivity loads.
function(hydrogen_add_app name)
	if (ANDROID)
		add_library(${name} SHARED ${ARGN})
		set_target_properties(${name} PROPERTIES OUTPUT_NAME main)
	else()
		add_executable(${name} ${ARGN})
	endif()
	# everything an app needs from the engine, so a project's CMakeLists.txt is two lines
	get_property(_libs GLOBAL PROPERTY HYDROGEN_APP_LIBS)
	get_property(_defs GLOBAL PROPERTY HYDROGEN_APP_DEFINITIONS)
	get_property(_incs GLOBAL PROPERTY HYDROGEN_APP_INCLUDES)
	target_link_libraries(${name} PRIVATE ${_libs})
	target_compile_options(${name} PRIVATE ${_defs})
	target_include_directories(${name} PRIVATE ${_incs})
	if (WIN32 AND NOT ANDROID)
		set_target_properties(${name} PROPERTIES WIN32_EXECUTABLE TRUE)
	endif()
	hydrogen_dxil(${name} ${ARGN})
	if (WIN32)
		# SDL3.dll next to the exe
		add_custom_command(TARGET ${name} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:${name}>)
	endif()
endfunction()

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

	add_executable(hydrogen EXCLUDE_FROM_ALL ${CMAKE_CURRENT_SOURCE_DIR}/tools/hydrogen/main.cpp ${CMAKE_CURRENT_SOURCE_DIR}/tools/hydrogen/shaders.cpp)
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

set_property(GLOBAL PROPERTY HYDROGEN_APP_LIBS ${CORE_LIBS})
set_property(GLOBAL PROPERTY HYDROGEN_APP_DEFINITIONS ${HY_DEFINITIONS})
set_property(GLOBAL PROPERTY HYDROGEN_APP_INCLUDES ${HYDROGEN_ENGINE_DIR}/src)
