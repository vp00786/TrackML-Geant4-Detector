cmake_minimum_required(VERSION 3.16)
project(TrackMLGeant4Detector)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Geant4
find_package(Geant4 REQUIRED ui_all vis_all)
include(${Geant4_USE_FILE})

# ROOT
find_package(ROOT CONFIG REQUIRED COMPONENTS Core RIO Tree
    PATHS "/home/vallari/Downloads/root/cmake"
    NO_DEFAULT_PATH
)

# TinyXML2
find_path(TINYXML2_INCLUDE_DIR tinyxml2.h)
find_library(TINYXML2_LIBRARY tinyxml2)

if(NOT TINYXML2_INCLUDE_DIR OR NOT TINYXML2_LIBRARY)
    message(FATAL_ERROR "TinyXML2 not found. Install libtinyxml2-dev.")
endif()

# Include directories
include_directories(
    ${PROJECT_SOURCE_DIR}/include
    ${TINYXML2_INCLUDE_DIR}
)

# Source files
file(GLOB SOURCES ${PROJECT_SOURCE_DIR}/src/*.cc)

# Exclude backup implementation
list(FILTER SOURCES EXCLUDE REGEX "DetectorConstruction_backup\\.cc$")

# Executable
add_executable(trackml_detector main.cc ${SOURCES})

# Link libraries
target_link_libraries(trackml_detector PRIVATE
    ${Geant4_LIBRARIES}
    ROOT::Core
    ROOT::RIO
    ROOT::Tree
    ${TINYXML2_LIBRARY}
)

# Copy runtime folders
file(COPY ${PROJECT_SOURCE_DIR}/macros DESTINATION ${PROJECT_BINARY_DIR})
file(COPY ${PROJECT_SOURCE_DIR}/data DESTINATION ${PROJECT_BINARY_DIR})
file(COPY ${PROJECT_SOURCE_DIR}/config DESTINATION ${PROJECT_BINARY_DIR})
