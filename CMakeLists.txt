cmake_minimum_required(VERSION 3.16)
# Project Name
project(InspireFaceCv VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ----------------------------------------------------------------------
# 1. Setup Qt
# ----------------------------------------------------------------------
find_package(Qt6 REQUIRED COMPONENTS Widgets Core Gui)

# ----------------------------------------------------------------------
# 2. Setup OpenCV
# ----------------------------------------------------------------------
# Pointing to the folder where OpenCVConfig.cmake is located
set(OpenCV_DIR "C:/3rdParty/opencv")
find_package(OpenCV REQUIRED)

# ----------------------------------------------------------------------
# 3. Setup InspireFace
# ----------------------------------------------------------------------
set(INSPIRE_SDK "C:/Users/user/InspireFace/build/install/InspireFace")

# HEADER FIX:
# This folder contains inspireface.h, intypedef.h, and herror.h
include_directories("${INSPIRE_SDK}/include")
include_directories("${INSPIRE_SDK}/include/inspireface")

# ----------------------------------------------------------------------
# 4. Define Executable
# ----------------------------------------------------------------------
qt_add_executable(appInspireFaceCv
    main.cpp
)

# Explicitly add include directories for the main app
target_include_directories(appInspireFaceCv PRIVATE 
    "${INSPIRE_SDK}/include" 
    "${INSPIRE_SDK}/include/inspireface"
)

# ----------------------------------------------------------------------
# 5. Link Libraries (Debug vs Release)
# ----------------------------------------------------------------------
target_link_libraries(appInspireFaceCv PRIVATE
    Qt6::Widgets
    ${OpenCV_LIBS}

    # --- InspireFace Libs ---
    "${INSPIRE_SDK}/lib/InspireFace.lib"
    "C:/Users/user/InspireFace/build/MNN/Release/MNN.lib"
)

# Prevent console window from popping up in Release mode
# Force console window to appear even in Release
set_target_properties(appInspireFaceCv PROPERTIES WIN32_EXECUTABLE OFF)

# Ensure qDebug() messages are printed in Release mode
target_compile_definitions(appInspireFaceCv PRIVATE QT_MESSAGELOGCONTEXT)

# ----------------------------------------------------------------------
# 6. TEST EXECUTABLE (Minimal SDK Test)
# ----------------------------------------------------------------------
add_executable(test_sdk
    test_sdk.cpp
)

# Link only InspireFace libs
target_link_libraries(test_sdk PRIVATE
    "${INSPIRE_SDK}/lib/InspireFace.lib"
    "C:/Users/user/InspireFace/build/MNN/Release/MNN.lib"
)

# Include InspireFace headers
target_include_directories(test_sdk PRIVATE "${INSPIRE_SDK}/include" "${INSPIRE_SDK}/include/inspireface")
