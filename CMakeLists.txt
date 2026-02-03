cmake_minimum_required(VERSION 3.10)
project(AdvImageProcessing VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows-specific settings
if(MSVC)
    add_compile_options(/W3)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
    set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

# =============================================================================
# Find Required Packages
# =============================================================================

# Find OpenCV
find_package(OpenCV REQUIRED)
if(OpenCV_FOUND)
    message(STATUS "OpenCV version: ${OpenCV_VERSION}")
    message(STATUS "OpenCV include dirs: ${OpenCV_INCLUDE_DIRS}")
endif()

# Find Boost
find_package(Boost REQUIRED COMPONENTS filesystem system)
if(Boost_FOUND)
    message(STATUS "Boost version: ${Boost_VERSION}")
    message(STATUS "Boost include dirs: ${Boost_INCLUDE_DIRS}")
endif()

# ONNX Runtime
set(ONNXRUNTIME_ROOT "" CACHE PATH "Path to ONNX Runtime installation")

if(NOT ONNXRUNTIME_ROOT)
    message(WARNING "ONNXRUNTIME_ROOT not set. Please set it to your ONNX Runtime installation path.")
else()
    set(ONNXRUNTIME_INCLUDE_DIRS "${ONNXRUNTIME_ROOT}/include")
    
    if(WIN32)
        set(ONNXRUNTIME_LIB "${ONNXRUNTIME_ROOT}/lib/onnxruntime.lib")
        set(ONNXRUNTIME_DLL "${ONNXRUNTIME_ROOT}/lib/onnxruntime.dll")
    elseif(APPLE)
        set(ONNXRUNTIME_LIB "${ONNXRUNTIME_ROOT}/lib/libonnxruntime.dylib")
    else()
        set(ONNXRUNTIME_LIB "${ONNXRUNTIME_ROOT}/lib/libonnxruntime.so")
    endif()
    
    if(EXISTS ${ONNXRUNTIME_LIB})
        message(STATUS "ONNX Runtime found: ${ONNXRUNTIME_LIB}")
    else()
        message(WARNING "ONNX Runtime library not found at: ${ONNXRUNTIME_LIB}")
    endif()
endif()

# =============================================================================
# Include Directories
# =============================================================================

include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${OpenCV_INCLUDE_DIRS}
    ${Boost_INCLUDE_DIRS}
    ${ONNXRUNTIME_INCLUDE_DIRS}
)

# =============================================================================
# Source Files
# =============================================================================

set(CORE_SOURCES
    src/SplitImg.cpp
    src/DatasetSplitter.cpp
    src/YamlCreator.cpp
    src/YoloTiledDetector.cpp
)

set(CORE_HEADERS
    include/SplitImg.h
    include/DatasetSplitter.h
    include/YamlCreator.h
    include/YoloTiledDetector.h
)

# =============================================================================
# Create Library
# =============================================================================

add_library(AdvImageProcessing STATIC ${CORE_SOURCES} ${CORE_HEADERS})

target_link_libraries(AdvImageProcessing
    ${OpenCV_LIBS}
    ${Boost_LIBRARIES}
    ${ONNXRUNTIME_LIB}
)

# =============================================================================
# Executables
# =============================================================================

# Main application
add_executable(image_processor src/main.cpp)
target_link_libraries(image_processor AdvImageProcessing)

# Split image utility
add_executable(split_image examples/split_image_example.cpp)
target_link_libraries(split_image AdvImageProcessing)

# Dataset splitter utility
add_executable(dataset_splitter examples/dataset_splitter_example.cpp)
target_link_libraries(dataset_splitter AdvImageProcessing)

# YAML creator utility
add_executable(yaml_creator examples/yaml_creator_example.cpp)
target_link_libraries(yaml_creator AdvImageProcessing)

# YOLO tiled detection
add_executable(yolo_tiled examples/yolo_tiled_example.cpp)
target_link_libraries(yolo_tiled AdvImageProcessing)

# Batch processing
add_executable(yolo_batch examples/yolo_batch_example.cpp)
target_link_libraries(yolo_batch AdvImageProcessing)

# =============================================================================
# Copy ONNX Runtime DLL to output directory (Windows only)
# =============================================================================

if(WIN32 AND EXISTS ${ONNXRUNTIME_DLL})
    add_custom_command(TARGET yolo_tiled POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${ONNXRUNTIME_DLL}
        $<TARGET_FILE_DIR:yolo_tiled>
    )
    add_custom_command(TARGET yolo_batch POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${ONNXRUNTIME_DLL}
        $<TARGET_FILE_DIR:yolo_batch>
    )
endif()

# =============================================================================
# Print Configuration Summary
# =============================================================================

message(STATUS "")
message(STATUS "=== Configuration Summary ===")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "OpenCV: ${OpenCV_VERSION}")
message(STATUS "Boost: ${Boost_VERSION}")
message(STATUS "ONNX Runtime: ${ONNXRUNTIME_ROOT}")
message(STATUS "============================")
message(STATUS "")