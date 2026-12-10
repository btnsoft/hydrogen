# hydrogen_add_app and hydrogen_dxil: used from the engine's source tree and from an installed
# package (find_package(hydrogen)) alike.

# Direct3D 12 on Windows: the HLSL that `hydrogen shaders` writes next to each generated
# <name>_shaders.cpp (in <name>_shaders_hlsl/) is compiled to DXIL with dxc from the Windows SDK.
# Without dxc the build still works and runs on Vulkan.
if (WIN32 AND NOT DEFINED HYDROGEN_DXC)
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

# An application: an executable, or on Android the libmain.so that SDLActivity loads.
function(hydrogen_add_app name)
	if (ANDROID)
		add_library(${name} SHARED ${ARGN})
		set_target_properties(${name} PROPERTIES OUTPUT_NAME main)
	else()
		add_executable(${name} ${ARGN})
	endif()
	target_link_libraries(${name} PRIVATE hydrogen::engine)
	if (WIN32)
		set_target_properties(${name} PROPERTIES WIN32_EXECUTABLE TRUE)
		# SDL3.dll next to the exe
		add_custom_command(TARGET ${name} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:${name}>)
	endif()
	hydrogen_dxil(${name} ${ARGN})
endfunction()
