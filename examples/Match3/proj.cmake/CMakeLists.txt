cmake_minimum_required(VERSION 3.24)
project (Match3)

add_subdirectory(../../../ oxygine-framework)

hydrogen_add_app(Match3 ../src/Board.cpp ../src/Jewel.cpp ../src/example.cpp ../src/main.cpp ../src/shared.cpp  ../src/Board.h ../src/Jewel.h ../src/example.h ../src/shared.h )
