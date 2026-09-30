cmake_minimum_required(VERSION 3.15)
project(engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

find_package(glfw3 3.3 REQUIRED)
find_package(OpenGL REQUIRED)

set(GLAD_DIR ${CMAKE_CURRENT_SOURCE_DIR}/lib/glad)
set(STB_IMAGE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/lib/stb_image)

if (NOT EXISTS "${GLAD_DIR}/include/glad/glad.h")
    message(FATAL_ERROR "Glad headers not found in ${GLAD_DIR}. Expected: ${GLAD_DIR}/include/glad/glad.h")
endif()

if (NOT EXISTS "${GLAD_DIR}/src/glad.c")
    message(FATAL_ERROR "Glad source not found in ${GLAD_DIR}. Expected: ${GLAD_DIR}/src/glad.c")
endif()

if (NOT EXISTS "${STB_IMAGE_DIR}/stb_image.h")
    message(FATAL_ERROR "STB Image headers not found in ${STB_IMAGE_DIR}. Expected: ${STB_IMAGE_DIR}/stb_image.h")
endif()

if (NOT EXISTS "${STB_IMAGE_DIR}/stb_image.cpp")
    message(FATAL_ERROR "STB Image source not found in ${STB_IMAGE_DIR}. Expected: ${STB_IMAGE_DIR}/stb_image.cpp")
endif()

add_library(stb_image STATIC
    ${STB_IMAGE_DIR}/stb_image.cpp
)

add_library(glad STATIC
    ${GLAD_DIR}/src/glad.c
)

target_include_directories(glad PUBLIC
    ${GLAD_DIR}/include
)

target_include_directories(stb_image PUBLIC ${STB_IMAGE_DIR})

add_executable(${PROJECT_NAME} 
    src/main.cpp
    src/shaders/shader.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${GLAD_DIR}/include
)

target_link_libraries(${PROJECT_NAME} PRIVATE 
    glfw
    OpenGL::GL
    glad
    stb_image
)

if (WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE gdi32 user32 shell32)
endif()

if (APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
        "-framework QuartzCore"
        "-framework CoreAudio"
        "-framework AudioToolbox"
    )
endif()

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/recources/shaders"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
)