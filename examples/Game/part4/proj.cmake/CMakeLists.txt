cmake_minimum_required(VERSION 3.24)
project (GamePart4)

# the engine, unless a parent project (the engine with HYDROGEN_BUILD_EXAMPLES) has it already
if (NOT TARGET hydrogen-engine)
	add_subdirectory(../../../../ hydrogen-engine)
endif()

hydrogen_add_app(GamePart4 ../src/Enemy.cpp ../src/Game.cpp ../src/GameMenu.cpp ../src/GameScene.cpp ../src/Joystick.cpp ../src/MainMenuScene.cpp ../src/MyButton.cpp ../src/Player.cpp ../src/Rocket.cpp ../src/Scene.cpp ../src/Unit.cpp ../src/example.cpp ../src/main.cpp ../src/res.cpp  ../src/Enemy.h ../src/Game.h ../src/GameMenu.h ../src/GameScene.h ../src/Joystick.h ../src/MainMenuScene.h ../src/MyButton.h ../src/Player.h ../src/Rocket.h ../src/Scene.h ../src/Unit.h ../src/example.h ../src/res.h )
