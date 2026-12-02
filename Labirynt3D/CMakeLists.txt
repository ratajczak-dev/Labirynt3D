
cmake_minimum_required(VERSION 3.20)

project(Labirynt3D LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Foldery zawierające nagłówki.
include_directories(
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/headers
        /usr/local/include
)

# Biblioteki systemowe.
link_directories(/usr/local/lib)

# Pobieranie plików źródłowych z folderu src.
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

# Tworzenie pliku wykonywalnego.
add_executable(Labirynt3D ${SOURCES})

# Wyszukiwanie bibliotek.
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)

# Podłączanie bibliotek.
target_link_libraries(Labirynt3D
        PRIVATE
        OpenGL::GL
        glfw
)
