cmake_minimum_required(VERSION 3.20)
project(rubiks-cube-solver-main)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(MODEL_SOURCES
        Model/RubiksCube.cpp
        Model/RubiksCube.h
        Model/RubiksCube3dArray.cpp
        Model/RubiksCube1dArray.cpp
        Model/RubiksCubeBitboard.cpp)

set(DB_SOURCES
        PatternDatabases/NibbleArray.cpp
        PatternDatabases/NibbleArray.h
        PatternDatabases/PatternDatabase.cpp
        PatternDatabases/PatternDatabase.h
        PatternDatabases/PermutationIndexer.h
        PatternDatabases/CornerPatternDatabase.cpp
        PatternDatabases/CornerPatternDatabase.h
        PatternDatabases/CornerDBMaker.cpp
        PatternDatabases/CornerDBMaker.h
        PatternDatabases/math.cpp
        PatternDatabases/math.h)

add_executable(rubiks_cube_solver
        ${MODEL_SOURCES}
        ${DB_SOURCES}
        main.cpp)

add_executable(rubiks_cube_tests
        ${MODEL_SOURCES}
        ${DB_SOURCES}
        tests/test_suite.cpp)

add_executable(rubiks_cube_bisect
        Model/RubiksCube.cpp
        tests/bisect_move.cpp)
