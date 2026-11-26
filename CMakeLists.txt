cmake_minimum_required(VERSION 4.0)
project(finale LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra -Wpedantic)

file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable(${PROJECT_NAME}
    main.cpp
    ${SRC_FILES}
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

# Third party headers
target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party"
)

# Link raylib 
if(WIN32)
    target_include_directories(${PROJECT_NAME} PRIVATE "C:/raylib/include")
    target_link_directories(${PROJECT_NAME} PRIVATE "C:/raylib/lib")
    target_link_libraries(${PROJECT_NAME} PRIVATE
        raylib
        opengl32
        gdi32
        winmm
    )
endif()

# 'run' target (relative to source directory instead of build so file paths work)
add_custom_target(run
    COMMAND $<TARGET_FILE:${PROJECT_NAME}>
    DEPENDS ${PROJECT_NAME}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
