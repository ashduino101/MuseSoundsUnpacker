cmake_minimum_required(VERSION 3.29)
project(musesounds-unpacker)

set(CMAKE_CXX_STANDARD 17)

include_directories(.)

add_executable(musesounds-unpacker
    main.cpp
        SampleFile.h
        SampleFile.cpp
        SPXReader.cpp
        SPXReader.h
        BinaryReader.cpp
        BinaryReader.h
        FileReader.cpp
        FileReader.h
        ScrambledSample.cpp
        ScrambledSample.h
)
target_link_libraries(musesounds-unpacker PRIVATE mbedtls mbedcrypto opus)