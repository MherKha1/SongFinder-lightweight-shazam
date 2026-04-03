cmake_minimum_required(VERSION 3.21)

project(LightweightShazam VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(FFTW3 CONFIG REQUIRED)
find_package(portaudio CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)
find_package(wxWidgets CONFIG REQUIRED)

add_executable(lightweight_shazam WIN32
    src/main.cpp
    src/App.cpp
    src/AppButton.cpp
    src/DatabaseHandler.cpp
    src/FingerPrinter.cpp
    src/MicrophoneRecorder.cpp
    src/Song.cpp
)

target_include_directories(lightweight_shazam
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(lightweight_shazam
    PRIVATE
        FFTW3::fftw3
        portaudio
        unofficial::sqlite3::sqlite3
        wx::core
        wx::base
)

target_compile_definitions(lightweight_shazam PRIVATE UNICODE _UNICODE)

if(MSVC)
    target_compile_options(lightweight_shazam PRIVATE /utf-8 /W4)
else()
    target_compile_options(lightweight_shazam PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_custom_command(
    TARGET lightweight_shazam
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/songs.db
        $<TARGET_FILE_DIR:lightweight_shazam>/songs.db
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/img
        $<TARGET_FILE_DIR:lightweight_shazam>/img
    VERBATIM
)