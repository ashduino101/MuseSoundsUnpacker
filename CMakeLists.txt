cmake_minimum_required(VERSION 3.29)
project(musesounds-unpacker)

set(CMAKE_CXX_STANDARD 17)

include_directories(.)

add_executable(musesounds-unpacker
    src/main.cpp
    src/SampleFile.h
    src/SampleFile.cpp
    src/SPXReader.cpp
    src/SPXReader.h
    src/BinaryReader.cpp
    src/BinaryReader.h
    src/FileReader.cpp
    src/FileReader.h
    src/ScrambledSample.cpp
    src/ScrambledSample.h
)
target_link_libraries(musesounds-unpacker PRIVATE mbedtls mbedcrypto opus)