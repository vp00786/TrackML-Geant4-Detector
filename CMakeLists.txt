cmake_minimum_required(VERSION 3.16)
project(TrackMLGeant4Detector)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Geant4 REQUIRED ui_all vis_all)
include(${Geant4_USE_FILE})

# ROOT configuration
find_package(ROOT CONFIG REQUIRED COMPONENTS Core RIO Tree
    PATHS "/home/vallari/Downloads/root/cmake"
    NO_DEFAULT_PATH
)

include_directories(
    ${PROJECT_SOURCE_DIR}/include
)

file(GLOB SOURCES ${PROJECT_SOURCE_DIR}/src/*.cc)

add_executable(trackml_detector main.cc ${SOURCES})

target_link_libraries(trackml_detector PRIVATE
    ${Geant4_LIBRARIES}
    ROOT::Core
    ROOT::RIO
    ROOT::Tree
)

file(COPY ${PROJECT_SOURCE_DIR}/macros DESTINATION ${PROJECT_BINARY_DIR})
file(COPY ${PROJECT_SOURCE_DIR}/data DESTINATION ${PROJECT_BINARY_DIR})
