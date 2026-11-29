# CMakeLists.txt
cmake_minimum_required(VERSION 3.20)
project(CS16Ox LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
  add_compile_options(/W4 /EHsc /MP)
  add_definitions(-DUNICODE -D_UNICODE -DWIN32_LEAN_AND_MEAN -DNOMINMAX)
endif()

add_library(CS16Ox SHARED
  src/dllmain.cpp
  src/hooks.cpp
  src/hooks.h
  src/render.cpp
  src/render.h
  src/menu.cpp
  src/menu.h
  src/features.cpp
  src/features.h
  src/engine.cpp
  src/engine.h
  src/config.cpp
  src/config.h
  src/sdk.h
  src/offsets.h
  src/util.h
)

target_include_directories(CS16Ox PRIVATE src)
target_link_libraries(CS16Ox PRIVATE user32 gdi32 opengl32 kernel32 psapi)
set_target_properties(CS16Ox PROPERTIES OUTPUT_NAME "cs16ox" PREFIX "" SUFFIX ".dll")

add_executable(CS16Injector
  injector/main.cpp
)
target_link_libraries(CS16Injector PRIVATE user32 kernel32 advapi32)
set_target_properties(CS16Injector PROPERTIES OUTPUT_NAME "CS16Injector")
