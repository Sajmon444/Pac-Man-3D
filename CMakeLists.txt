cmake_minimum_required(VERSION 3.20)
project(Pac-Man-3D C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Wyszukanie zainstalowanych pakietów OpenGL oraz GLFW
find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)

# Pliki źródłowe pogrupowane tematycznie
add_executable(${PROJECT_NAME}
        src/main.cpp
        third_party/glad.c
        third_party/stb_truetype.h

        src/app/App.cpp
        src/app/App.h
        src/app/GameState.h

        src/audio/AudioManager.cpp
        src/audio/AudioManager.h
        src/audio/AudioSettings.h

        src/math/Math3D.cpp
        src/math/Math3D.h

        src/graphics/Shader.cpp
        src/graphics/Shader.h
        src/graphics/Mesh.cpp
        src/graphics/Mesh.h
        src/graphics/ObjLoader.cpp
        src/graphics/ObjLoader.h
        src/graphics/SceneShaders.h

        src/physics/MazeCollider.cpp
        src/physics/MazeCollider.h

        src/game/SceneConstants.h
        src/game/Pacman.cpp
        src/game/Pacman.h
        src/game/Ghost.cpp
        src/game/Ghost.h
        src/game/ThirdPersonCamera.cpp
        src/game/ThirdPersonCamera.h
        src/game/MazeScene.cpp
        src/game/MazeScene.h

        src/ui/MenuRenderer.cpp
        src/ui/MenuRenderer.h
        src/ui/TextRenderer.cpp
        src/ui/TextRenderer.h
)

# Ścieżki do nagłówków projektu, GLAD oraz bibliotek third_party
target_include_directories(${PROJECT_NAME} PRIVATE include src third_party)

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
