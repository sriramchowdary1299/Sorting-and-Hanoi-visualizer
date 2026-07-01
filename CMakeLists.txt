cmake_minimum_required(VERSION 3.10)
project(SDEVisualizer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(run main.cpp)
find_package(SFML 3 COMPONENTS Graphics Window System Audio Network REQUIRED)
target_link_libraries(run SFML::Graphics SFML::Window SFML::System SFML::Audio SFML::Network)
install(TARGETS run DESTINATION .)

file(GLOB RUNTIME_DLLS "${CMAKE_SOURCE_DIR}/*.dll")
install(FILES ${RUNTIME_DLLS} DESTINATION .)
set(CPACK_GENERATOR "ZIP") 
set(CPACK_PACKAGE_NAME "SDEVisualizer-Standalone")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)

include(CPack)