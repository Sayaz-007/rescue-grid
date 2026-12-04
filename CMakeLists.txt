cmake_minimum_required(VERSION 3.15)

project(RescueGrid
    VERSION 0.1.0
    DESCRIPTION "Disaster response and evacuation simulator"
    LANGUAGES CXX
)

# Standard C++ configuration
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile commands for tool integration
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Core domain library
add_library(rescuegrid_core STATIC
    src/CityGrid.cpp
    src/EvacuationPlanner.cpp
    src/Position.cpp
    src/Incident.cpp
    src/Responder.cpp
    src/ResponderRole.cpp
    src/RescueVehicle.cpp
    src/VehicleRole.cpp
    src/RescueManager.cpp
    src/RoutePlanner.cpp
    src/SimulationEngine.cpp
)

target_include_directories(rescuegrid_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Application executable target
add_executable(RescueGrid
    src/main.cpp
)

target_link_libraries(RescueGrid PRIVATE rescuegrid_core)

# Native Windows desktop interface; the console application remains available.
if(WIN32)
    add_executable(rescuegrid_desktop WIN32
        src/desktop_main.cpp
    )
    target_link_libraries(rescuegrid_desktop PRIVATE rescuegrid_core user32 gdi32 gdiplus)
    if(MSVC)
        target_compile_options(rescuegrid_desktop PRIVATE /W4 /permissive-)
    else()
        target_compile_options(rescuegrid_desktop PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()

# Compiler warning flags
if(MSVC)
    target_compile_options(rescuegrid_core PRIVATE /W4 /permissive-)
    target_compile_options(RescueGrid PRIVATE /W4 /permissive-)
else()
    target_compile_options(rescuegrid_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(RescueGrid PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Automated unit testing target and CTest integration
enable_testing()

add_executable(rescuegrid_tests
    tests/test_main.cpp
)

target_link_libraries(rescuegrid_tests PRIVATE rescuegrid_core)

if(MSVC)
    target_compile_options(rescuegrid_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(rescuegrid_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME CoreClassTests COMMAND rescuegrid_tests)

# Standalone performance benchmarks (kept out of CTest because timing varies by machine).
add_executable(rescuegrid_benchmarks
    benchmarks/benchmark_main.cpp
)
target_link_libraries(rescuegrid_benchmarks PRIVATE rescuegrid_core)

if(MSVC)
    target_compile_options(rescuegrid_benchmarks PRIVATE /W4 /permissive-)
else()
    target_compile_options(rescuegrid_benchmarks PRIVATE -Wall -Wextra -Wpedantic)
endif()
