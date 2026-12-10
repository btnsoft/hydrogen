cmake_minimum_required(VERSION 3.24)
project (HelloWorld)

# the engine, unless a parent project (the engine with HYDROGEN_BUILD_EXAMPLES) has it already
if (NOT TARGET hydrogen-engine)
	add_subdirectory(../../../ hydrogen-engine)
endif()

hydrogen_add_app(HelloWorld ../src/example.cpp ../src/main.cpp  ../src/example.h )
