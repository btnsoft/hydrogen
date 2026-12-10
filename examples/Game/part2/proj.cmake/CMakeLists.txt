cmake_minimum_required(VERSION 3.24)
project (GamePart2)

# the engine, unless a parent project (the engine with HYDROGEN_BUILD_EXAMPLES) has it already
if (NOT TARGET hydrogen-engine)
	add_subdirectory(../../../../ hydrogen-engine)
endif()

hydrogen_add_app(GamePart2 ../src/Enemy.cpp ../src/Game.cpp ../src/Joystick.cpp ../src/Player.cpp ../src/Rocket.cpp ../src/Unit.cpp ../src/example.cpp ../src/main.cpp ../src/res.cpp  ../src/Enemy.h ../src/Game.h ../src/Joystick.h ../src/Player.h ../src/Rocket.h ../src/Unit.h ../src/example.h ../src/res.h )
