cmake_minimum_required(VERSION 3.18)
project(ArchImgProc LANGUAGES CXX)

# ---------------------
# Settings
# ---------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------
# vcpkg toolchain
# ---------------------
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    message(STATUS "Using vcpkg toolchain")
    set(CMAKE_TOOLCHAIN_FILE "C:/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()

# ---------------------
# Find Packages
# ---------------------
find_package(OpenCV REQUIRED)
find_package(Boost REQUIRED COMPONENTS filesystem system)

# ---------------------
# ONNX Runtime GPU (manual)
# ---------------------
set(ONNXRUNTIME_INCLUDE_DIR "C:/vcpkg/installed/x64-windows/include")
set(ONNXRUNTIME_LIB_DIR "C:/vcpkg/installed/x64-windows/lib")

set(ONNXRUNTIME_LIBS
    "${ONNXRUNTIME_LIB_DIR}/onnxruntime.lib"
    "${ONNXRUNTIME_LIB_DIR}/onnxruntime_providers_cuda.lib"
    "${ONNXRUNTIME_LIB_DIR}/onnxruntime_providers_shared.lib"
)

# ---------------------
# Source Files
# ---------------------
file(GLOB_RECURSE PROJECT_SOURCES
    "${CMAKE_SOURCE_DIR}/src/*.cpp"
)

file(GLOB_RECURSE PROJECT_HEADERS
    "${CMAKE_SOURCE_DIR}/include/*.h"
)

# ---------------------
# Create the executable
# ---------------------
add_executable(${PROJECT_NAME} ${PROJECT_SOURCES} ${PROJECT_HEADERS})

# ---------------------
# Include Directories
# ---------------------
target_include_directories(${PROJECT_NAME} PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${Boost_INCLUDE_DIRS}
    "${CMAKE_SOURCE_DIR}/include"
    "${ONNXRUNTIME_INCLUDE_DIR}"
)

# ---------------------
# Link Libraries
# ---------------------
target_link_libraries(${PROJECT_NAME} PRIVATE
    ${OpenCV_LIBS}
    Boost::filesystem
    Boost::system
    ${ONNXRUNTIME_LIBS}
)

# ---------------------
# Copy ONNX Runtime DLLs if needed
# ---------------------
file(GLOB ONNXRUNTIME_DLLS "${ONNXRUNTIME_LIB_DIR}/*.dll")
foreach(dll ${ONNXRUNTIME_DLLS})
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${dll}" $<TARGET_FILE_DIR:${PROJECT_NAME}>)
endforeach()

# ---------------------
# Output folder
# ---------------------
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# ---------------------
# Debug info
# ---------------------
message(STATUS "OpenCV includes: ${OpenCV_INCLUDE_DIRS}")
message(STATUS "Boost includes: ${Boost_INCLUDE_DIRS}")
message(STATUS "ONNX Runtime include: ${ONNXRUNTIME_INCLUDE_DIR}")
message(STATUS "ONNX Runtime libs: ${ONNXRUNTIME_LIBS}")
