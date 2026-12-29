cmake_minimum_required(VERSION 3.28)

project(
    GroverSearchVisualizer
    VERSION 0.1.0
    DESCRIPTION "Interactive simulator and visualizer for Grover's quantum search algorithm"
    LANGUAGES C CXX
)

# ------------------------------------------------------------------------------
# C++17 Standard Configuration
# ------------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build static dependencies by default so executables run standalone on Windows
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build static libraries by default")

# ------------------------------------------------------------------------------
# Dependencies via CMake FetchContent (Pinned Versions)
# ------------------------------------------------------------------------------
include(FetchContent)

# Configure SFML 3.0.1 to build only the required desktop/graphics modules
set(SFML_BUILD_AUDIO OFF CACHE BOOL "Disable SFML Audio module" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "Disable SFML Network module" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "Disable SFML examples" FORCE)
set(SFML_BUILD_TEST_SUITE OFF CACHE BOOL "Disable SFML test suite" FORCE)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG        3.0.1
    GIT_SHALLOW    TRUE
)

# Configure GoogleTest v1.16.0
set(gtest_force_shared_crt ON CACHE BOOL "Use shared CRT on Windows" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "Disable GoogleTest installation" FORCE)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.16.0
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(SFML googletest)

# ------------------------------------------------------------------------------
# Common Compiler Warnings & MinGW Runtime Linking
# ------------------------------------------------------------------------------
add_library(gsv_project_options INTERFACE)

if(MSVC)
    target_compile_options(gsv_project_options INTERFACE /W4 /permissive-)
else()
    target_compile_options(gsv_project_options INTERFACE -Wall -Wextra -Wpedantic)
endif()

if(MINGW)
    # Statically link libgcc and libstdc++ so executables avoid conflicts with
    # legacy MinGW installations on system PATH.
    target_link_options(
        gsv_project_options
        INTERFACE
            -static-libgcc
            -static-libstdc++
    )
endif()

# ------------------------------------------------------------------------------
# Core Simulation & Analysis Library (Independent of SFML)
# ------------------------------------------------------------------------------
add_library(
    gsv_engine
    STATIC
        src/core/QuantumState.cpp
        src/core/QuantumRegister.cpp
        src/core/SearchSpace.cpp
        src/algorithms/GroverAlgorithm.cpp
        src/algorithms/Oracle.cpp
        src/algorithms/DiffusionOperator.cpp
        src/algorithms/LinearSearch.cpp
        src/analysis/ProbabilityCalculator.cpp
        src/analysis/Measurement.cpp
        src/analysis/ComplexityAnalyzer.cpp
        src/analysis/TheoreticalModel.cpp
        src/analysis/Experiment.cpp
        src/utils/CSVExporter.cpp
        src/utils/InputValidator.cpp
)

target_include_directories(
    gsv_engine
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(
    gsv_engine
    PRIVATE
        gsv_project_options
)

# ------------------------------------------------------------------------------
# SFML 3 Visualization Library
# ------------------------------------------------------------------------------
add_library(
    gsv_visualization
    STATIC
        src/visualization/Application.cpp
        src/visualization/MainWindow.cpp
        src/visualization/ProbabilityChart.cpp
        src/visualization/ControlPanel.cpp
        src/visualization/StatisticsPanel.cpp
        src/visualization/UIComponents.cpp
)

target_include_directories(
    gsv_visualization
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(
    gsv_visualization
    PUBLIC
        gsv_engine
        SFML::Graphics
        SFML::Window
        SFML::System
    PRIVATE
        gsv_project_options
)

# ------------------------------------------------------------------------------
# Main Desktop Application Executable
# ------------------------------------------------------------------------------
add_executable(
    GroverSearchVisualizer
    src/main.cpp
)

target_link_libraries(
    GroverSearchVisualizer
    PRIVATE
        gsv_visualization
        gsv_project_options
)

if(MINGW)
    # Copy libwinpthread-1.dll next to the built binaries so ctest and the GUI
    # executable run standalone without requiring the compiler bin dir on PATH.
    get_filename_component(GSV_MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    find_file(
        GSV_WINPTHREAD_DLL
        NAMES libwinpthread-1.dll
        PATHS "${GSV_MINGW_BIN_DIR}"
        NO_DEFAULT_PATH
    )
    if(GSV_WINPTHREAD_DLL)
        file(COPY "${GSV_WINPTHREAD_DLL}" DESTINATION "${CMAKE_BINARY_DIR}")
        add_custom_command(
            TARGET GroverSearchVisualizer
            POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${GSV_WINPTHREAD_DLL}"
                "$<TARGET_FILE_DIR:GroverSearchVisualizer>"
            COMMENT "Copying MinGW runtime DLL (libwinpthread-1.dll) to output directory"
        )
    endif()
endif()

# ------------------------------------------------------------------------------
# Standalone CLI Experiment Runner (Independent of SFML)
# ------------------------------------------------------------------------------
add_executable(
    GroverExperiments
    experiments/run_experiments.cpp
)

target_link_libraries(
    GroverExperiments
    PRIVATE
        gsv_engine
        gsv_project_options
)

# ------------------------------------------------------------------------------
# Unit Testing Suite (GoogleTest + CTest)
# ------------------------------------------------------------------------------
include(CTest)

if(BUILD_TESTING)
    add_executable(
        GroverSearchTests
        tests/test_smoke.cpp
        tests/QuantumStateTests.cpp
        tests/QuantumRegisterTests.cpp
        tests/SearchSpaceTests.cpp
        tests/OracleTests.cpp
        tests/DiffusionOperatorTests.cpp
        tests/GroverAlgorithmTests.cpp
        tests/LinearSearchTests.cpp
        tests/ProbabilityCalculatorTests.cpp
        tests/TheoreticalModelTests.cpp
        tests/ComplexityAnalyzerTests.cpp
        tests/MeasurementTests.cpp
        tests/CSVExporterTests.cpp
        tests/ExperimentTests.cpp
        tests/InputValidatorTests.cpp
        tests/IntegrationTests.cpp
    )

    target_link_libraries(
        GroverSearchTests
        PRIVATE
            gsv_engine
            GTest::gtest_main
            gsv_project_options
    )

    include(GoogleTest)
    gtest_discover_tests(GroverSearchTests)

    add_executable(
        GroverVisualizationTests
        tests/VisualizationTests.cpp
    )

    target_link_libraries(
        GroverVisualizationTests
        PRIVATE
            gsv_visualization
            GTest::gtest_main
            gsv_project_options
    )

    gtest_discover_tests(GroverVisualizationTests)
endif()
