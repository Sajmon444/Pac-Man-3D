cmake_minimum_required(VERSION 3.20)
project(Pac-Man-3D C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Wyszukanie zainstalowanych pakietów OpenGL oraz GLFW
find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)

# Pliki źródłowe (kompilujemy glad.c razem z main.cpp)
add_executable(${PROJECT_NAME}
        src/main.cpp
        src/glad.c
        src/Shader.cpp
        src/Shader.h
        src/MenuRenderer.cpp
        src/MenuRenderer.h
        src/stb_truetype.h
        src/TextRenderer.cpp
        src/TextRenderer.h
        src/MazeScene.cpp
        src/MazeScene.h
)

# Ścieżka do nagłówków GLAD (folder include/glad/glad.h)
target_include_directories(${PROJECT_NAME} PRIVATE include)

# Linkowanie bibliotek systemowych
target_link_libraries(${PROJECT_NAME} PRIVATE
        OpenGL::GL
        glfw
        ${CMAKE_DL_LIBS}
)

# Kopiowanie zasobów (czcionek) do katalogu wynikowego obok pliku wykonywalnego
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/assets
)