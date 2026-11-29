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
