cmake_minimum_required(VERSION 3.24)
project (DemoBox2D)

# the engine, unless a parent project (the engine with HYDROGEN_BUILD_EXAMPLES) has it already
if (NOT TARGET hydrogen-engine)
	add_subdirectory(../../../ hydrogen-engine)
endif()

file(GLOB_RECURSE BOX2DSRC
		../box2d/*.cpp
		../box2d/*.h)

hydrogen_add_app(DemoBox2D ${BOX2DSRC} ../src/Box2DDebugDraw.cpp ../src/box2d_shaders.cpp ../src/main.cpp ../src/example.cpp  ../src/Box2DDebugDraw.h ../src/example.h )
source_group(box2d FILES ${BOX2DSRC})
target_include_directories(DemoBox2D PRIVATE ../box2d)
