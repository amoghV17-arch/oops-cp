cmake_minimum_required(VERSION 3.16)
project(PredictLib VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /WX-)
else()
    add_compile_options(-Wall -Wextra)
endif()

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

set(CORE_SOURCES
    src/regressors/SimpleLinearRegressor.cpp
    src/regressors/MultipleLinearRegressor.cpp
    src/metrics/Metrics.cpp
    src/data/Dataset.cpp
    src/persistence/ModelIO.cpp
    src/session/Session.cpp
    src/cli/CliApp.cpp
    src/api/ApiServer.cpp
)

add_library(predictlib_core STATIC ${CORE_SOURCES})

if(WIN32)
    target_link_libraries(predictlib_core PUBLIC ws2_32)
endif()

add_executable(predictlib src/main.cpp)
target_link_libraries(predictlib PRIVATE predictlib_core)
if(MINGW)
    target_link_options(predictlib PRIVATE -static -static-libgcc -static-libstdc++)
endif()

# Tests Target (Milestone 9)
enable_testing()

set(TEST_SOURCES
    tests/catch_amalgamated.cpp
    tests/test_matrix.cpp
    tests/test_regressors.cpp
    tests/test_metrics.cpp
    tests/test_dataset.cpp
    tests/test_session.cpp
    tests/test_modelio.cpp
    tests/test_api.cpp
)

add_executable(predictlib_tests ${TEST_SOURCES})
target_include_directories(predictlib_tests PRIVATE tests)
target_link_libraries(predictlib_tests PRIVATE predictlib_core)

# Disable warnings on amalgamated third-party catch file
set_source_files_properties(tests/catch_amalgamated.cpp PROPERTIES COMPILE_OPTIONS "-w")

if(MINGW)
    target_link_options(predictlib_tests PRIVATE -static -static-libgcc -static-libstdc++)
endif()

add_test(NAME AllTests COMMAND predictlib_tests)
set_tests_properties(AllTests PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
