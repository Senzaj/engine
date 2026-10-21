cmake_minimum_required(VERSION 3.15)
project(engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

set(ASSIMP_BUILD_TESTS OFF CACHE INTERNAL "Build assimp tests")
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE INTERNAL "Build assimp tools")
set(ASSIMP_INSTALL OFF CACHE INTERNAL "Disable assimp install target")
set(INJECT_DEBUG_POSTFIX OFF CACHE INTERNAL "Disable debug postfix for libraries")

set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE INTERNAL "")
set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE INTERNAL "")
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE INTERNAL "")
set(ASSIMP_BUILD_FBX_IMPORTER ON CACHE INTERNAL "")
set(ASSIMP_BUILD_BLEND_IMPORTER ON CACHE INTERNAL "")
set(ASSIMP_BUILD_COLLADA_IMPORTER ON CACHE INTERNAL "")
set(ASSIMP_BUILD_STL_IMPORTER ON CACHE INTERNAL "")

set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE INTERNAL "Treat assimp warnings as errors")


if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID MATCHES "AppleClang")
    add_compile_options(-Wno-error=nontrivial-memcall -Wno-nontrivial-memcall)
endif()

include(FetchContent)
FetchContent_Declare(
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp
    GIT_TAG        v5.4.3 
)
FetchContent_MakeAvailable(assimp)


find_package(glfw3 3.3 REQUIRED)
find_package(OpenGL REQUIRED)

set(GLAD_DIR ${CMAKE_CURRENT_SOURCE_DIR}/lib/glad)
set(STB_IMAGE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/lib/stb_image)
set(GLM_DIR ${CMAKE_CURRENT_SOURCE_DIR}/lib/glm)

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

add_library(glm INTERFACE)

target_include_directories(glad PUBLIC
    ${GLAD_DIR}/include
)

target_include_directories(stb_image PUBLIC ${STB_IMAGE_DIR})

target_include_directories(glm INTERFACE ${GLM_DIR})
add_library(glm::glm ALIAS glm)

add_executable(${PROJECT_NAME} 
    src/main.cpp
    src/shader/shader.cpp
    src/camera/camera.cpp
    src/mesh/mesh.cpp
    src/model/model.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
 ${CMAKE_CURRENT_SOURCE_DIR}/src 
    ${GLAD_DIR}/include
)

target_link_libraries(${PROJECT_NAME} PRIVATE 
    glfw
    OpenGL::GL
    glad
    stb_image
    glm::glm
    assimp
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
    "${CMAKE_CURRENT_SOURCE_DIR}/resources"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/resources"
)