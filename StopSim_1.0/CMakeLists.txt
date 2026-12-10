#----------------------------------------------------------------------------
# Setup the project
cmake_minimum_required(VERSION 2.6 FATAL_ERROR)
project(StopSim)

#----------------------------------------------------------------------------
# Find Geant4 package, activating all available UI and Vis drivers by default
# You can set WITH_GEANT4_UIVIS to OFF via the command line or ccmake/cmake-gui
# to build a batch mode only executable
#
option(WITH_GEANT4_UIVIS "Build example with Geant4 UI and Vis drivers" ON)
if(WITH_GEANT4_UIVIS)
  find_package(Geant4 REQUIRED ui_all vis_all)
else()
  find_package(Geant4 REQUIRED)
endif()

#----------------------------------------------------------------------------
# Setup Geant4 include directories and compile definitions
#
include(${Geant4_USE_FILE})

#----------------------------------------------------------------------------
# Find ROOT (required package)
#
find_package(ROOT)
if(NOT ROOT_FOUND)
  message(STATUS "ROOT package not found. --> cannot build StopSim")  
  return()
endif()

#----------------------------------------------------------------------------
# extra compiler flags
set( CMAKE_CXX_FLAGS "-Wno-unused-parameter" )

#----------------------------------------------------------------------------
# Locate sources and headers for this project
#
include_directories(${PROJECT_SOURCE_DIR}/include
                    ${Geant4_INCLUDE_DIR}
                    ${ROOT_INCLUDE_DIR})
file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.*)

#----------------------------------------------------------------------------
# Add the executable, and link it to the Geant4 libraries
#
add_executable(StopSim StopSim.cc ${sources} ${headers})
target_link_libraries(StopSim ${Geant4_LIBRARIES} ${ROOT_LIBRARIES} )

# Every function overriding a Geant4 virtual must say so: if Geant4 changes a
# signature (as CorrectionsAlongStep did in 11.0), the build fails instead of
# StopSim's version silently never being called.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(StopSim PRIVATE -Wsuggest-override -Werror=suggest-override)
endif()

#----------------------------------------------------------------------------
# Install the executable to 'bin' directory under CMAKE_INSTALL_PREFIX
#
install(TARGETS StopSim DESTINATION bin)

