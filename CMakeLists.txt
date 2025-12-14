cmake_minimum_required(VERSION 3.15)
project(SolarSystemLab)


set(CMAKE_CXX_STANDARD 17)

set(DEPS_DIR ${CMAKE_SOURCE_DIR}/dependencies)


set(GLFW_DIR "${DEPS_DIR}/glfw")
include_directories("${GLFW_DIR}/include")
link_directories("${GLFW_DIR}/lib-vc2022") # УВАГА: Перевірте назву папки lib у вас (lib-vc2022 або lib-vc2019)


set(GLEW_DIR "${DEPS_DIR}/glew")
include_directories("${GLEW_DIR}/include")
link_directories("${GLEW_DIR}/lib/Release/x64") # Шлях до .lib файлу glew32s.lib


include_directories("${DEPS_DIR}/glm")


include(FetchContent)
FetchContent_Declare(
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG v5.2.5 # Версія
)

set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(assimp)



add_executable(SolarSystemLab main.cpp stb_image_impl.cpp)



target_link_libraries(SolarSystemLab
    glfw3.lib       # З папки dependencies/glfw
    opengl32.lib    # Системна Windows
    glu32.lib       # Системна Windows
    glew32s.lib     # Статична версія GLEW (з dependencies/glew)
    assimp          # Ціль з FetchContent
)


add_custom_command(TARGET SolarSystemLab POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    $<TARGET_FILE:assimp>
    $<TARGET_FILE_DIR:SolarSystemLab>
)


target_compile_definitions(SolarSystemLab PRIVATE GLEW_STATIC)