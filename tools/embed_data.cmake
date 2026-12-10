# Rebuilds embedded data: copies a source folder, packs the atlases of its resource list with
# `hydrogen atlas`, drops the images that went into them and compiles the rest into C++.
#
#   cmake -DHYDROGEN=<hydrogen tool> -DSOURCE=<folder> -DDATA=<work folder> -DLIST=<list, relative>
#         -DREMOVE=<folders packed into atlases, relative> -DOUTPUT=<file.cpp> -DSYMBOL=<name>
#         [-DINCLUDE=<header>] -P tools/embed_data.cmake
foreach(v HYDROGEN SOURCE DATA LIST OUTPUT SYMBOL)
	if (NOT DEFINED ${v})
		message(FATAL_ERROR "embed_data.cmake: ${v} is not set")
	endif()
endforeach()
if (NOT DEFINED INCLUDE)
	set(INCLUDE "hydrogen/core/MemoryFileSystem.h")
endif()

file(REMOVE_RECURSE ${DATA})
file(COPY ${SOURCE}/ DESTINATION ${DATA})
execute_process(COMMAND ${HYDROGEN} atlas ${DATA}/${LIST} COMMAND_ERROR_IS_FATAL ANY)
foreach(r ${REMOVE})
	file(REMOVE_RECURSE ${DATA}/${r})
endforeach()
execute_process(COMMAND ${HYDROGEN} embed ${DATA} ${OUTPUT} ${SYMBOL} --include ${INCLUDE} COMMAND_ERROR_IS_FATAL ANY)
