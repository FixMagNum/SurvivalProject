cmake_minimum_required(VERSION 3.25)
project(SurvivalProject LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(WIN32 AND NOT MSVC)
    get_filename_component(MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    get_filename_component(MINGW_ROOT_DIR "${MINGW_BIN_DIR}" DIRECTORY)
    list(APPEND CMAKE_PREFIX_PATH "${MINGW_ROOT_DIR}")
endif()

find_package(OpenGL REQUIRED)
find_package(glfw3  REQUIRED)
find_package(OpenAL REQUIRED)

add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)

add_library(glm INTERFACE)
target_include_directories(glm INTERFACE external/glm)

add_library(FastNoiseLite INTERFACE)
target_include_directories(FastNoiseLite INTERFACE external/FastNoiseLite/Cpp)

add_library(stb STATIC external/stb_impl.cpp)
target_include_directories(stb PUBLIC external/stb)

add_library(imgui STATIC
    external/imgui/imgui.cpp
    external/imgui/imgui_draw.cpp
    external/imgui/imgui_tables.cpp
    external/imgui/imgui_widgets.cpp
    external/imgui/backends/imgui_impl_glfw.cpp
    external/imgui/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC external/imgui external/imgui/backends)
target_link_libraries(imgui PUBLIC glfw glad)

add_executable(SurvivalProject
    src/Audio.cpp
    src/Camera.cpp
    src/Chunk.cpp
    src/Frustum.cpp
    src/Hotbar.cpp
    src/Inventory.cpp
    src/ItemDragger.cpp
    src/Main.cpp
    src/Player.cpp
    src/World.cpp
    src/core/QuadMesh.cpp
    src/core/Shader.cpp
    src/core/SkyDomeMesh.cpp
    src/core/Texture.cpp
    src/core/TextureArray.cpp
    src/renderer/BlockOutlineRenderer.cpp
    src/renderer/HotbarRenderer.cpp
    src/renderer/HUDRenderer.cpp
    src/renderer/InventoryRenderer.cpp
    src/renderer/SkyRenderer.cpp
    src/renderer/TextRenderer.cpp
    src/renderer/WorldRenderer.cpp
    src/utils/FileUtils.cpp
)

target_include_directories(SurvivalProject PRIVATE src)

if(MSVC)
    target_compile_options(SurvivalProject PRIVATE /W4 /utf-8 /MP)
    target_compile_definitions(SurvivalProject PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(SurvivalProject PRIVATE -Wall -Wextra)
    target_compile_options(SurvivalProject PRIVATE $<$<CONFIG:Release>:-O3 -DNDEBUG>)
    target_link_options(SurvivalProject PRIVATE $<$<CONFIG:Release>:-s -flto>)
    if (WIN32)
        target_link_options(SurvivalProject PRIVATE -static-libgcc -static-libstdc++)
    endif()
endif()

target_compile_definitions(SurvivalProject PRIVATE GLFW_INCLUDE_NONE)

target_link_libraries(SurvivalProject PRIVATE
    glad
    glfw
    glm
    FastNoiseLite
    stb
    imgui
    OpenAL::OpenAL
    OpenGL::GL
)

add_custom_target(SyncAssets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            "${CMAKE_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:SurvivalProject>/assets"
    COMMENT "Syncing assets next to the executable"
)

add_dependencies(SurvivalProject SyncAssets)

if(WIN32 AND NOT MSVC)
    add_custom_command(TARGET SurvivalProject POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${MINGW_BIN_DIR}/libopenal-1.dll"
                "${MINGW_BIN_DIR}/glfw3.dll"
                "${MINGW_BIN_DIR}/libgcc_s_seh-1.dll"
                "${MINGW_BIN_DIR}/libstdc++-6.dll"
                "${MINGW_BIN_DIR}/libwinpthread-1.dll"
                "$<TARGET_FILE_DIR:SurvivalProject>/"
        COMMENT "Syncing runtime DLLs next to the executable"
    )
endif()