cmake_minimum_required(VERSION 3.24)
project (HelloWorld)

add_subdirectory(../../../ oxygine-framework)
add_definitions(${OXYGINE_DEFINITIONS})
include_directories(${OXYGINE_INCLUDE_DIRS})

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OXYGINE_CXX_FLAGS}")

hydrogen_add_app(HelloWorld ../src/example.cpp ../src/main.cpp  ../src/example.h )
target_link_libraries(HelloWorld ${OXYGINE_CORE_LIBS})



if (WIN32) #disable console mode for VC++
	set_target_properties(HelloWorld PROPERTIES WIN32_EXECUTABLE TRUE)
endif(WIN32)


