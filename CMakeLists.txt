cmake_minimum_required(VERSION 3.16)
project(AhYooEchoesOfEarth C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# raylib 5.5 prebuilt (third_party/) - native OpenGL, no web wrapper.
if(WIN32)
  set(RAYLIB_DIR ${CMAKE_SOURCE_DIR}/third_party/raylib-5.5_win64_mingw-w64)
else()
  set(RAYLIB_DIR ${CMAKE_SOURCE_DIR}/third_party/raylib-5.5_linux_amd64)
endif()

file(GLOB LUA_SOURCES third_party/lua-5.4.7/src/*.c)
add_executable(EchoesOfEarth
  src/main.cpp src/game.cpp src/play.cpp src/ui.cpp src/screens2.cpp
  src/audio.cpp src/rhythm.cpp src/save.cpp src/mods.cpp src/lua_host.cpp
  src/screens3.cpp src/cloud.cpp
  ${LUA_SOURCES})
target_include_directories(EchoesOfEarth PRIVATE src ${RAYLIB_DIR}/include
  third_party/lua-5.4.7/src)
target_link_libraries(EchoesOfEarth PRIVATE ${RAYLIB_DIR}/lib/libraylib.a)
if(WIN32)
  target_link_libraries(EchoesOfEarth PRIVATE opengl32 gdi32 winmm winhttp ws2_32 shell32)
  target_link_options(EchoesOfEarth PRIVATE -static -static-libgcc -static-libstdc++ -mwindows)
else()
  find_library(GL_LIB GL)
  if(NOT GL_LIB)
    set(GL_LIB /usr/lib/x86_64-linux-gnu/libGL.so.1)
  endif()
  target_link_libraries(EchoesOfEarth PRIVATE ${GL_LIB} m pthread dl rt X11)
endif()
if(NOT MSVC)
  target_compile_options(EchoesOfEarth PRIVATE -O2 -Wall -Wno-unused-parameter)
endif()
