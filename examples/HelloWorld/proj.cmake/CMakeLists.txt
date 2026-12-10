cmake_minimum_required(VERSION 3.24)
project (HelloWorld)

add_subdirectory(../../../ oxygine-framework)

hydrogen_add_app(HelloWorld ../src/example.cpp ../src/main.cpp  ../src/example.h )
