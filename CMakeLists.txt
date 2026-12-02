cmake_minimum_required(VERSION 3.15)
project(linux-loader)
enable_language(ASM)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.1 REQUIRED)

set(SOURCES src/main.c src/copy.S)

add_executable(linux-loader ${SOURCES})
target_compile_options(linux-loader PRIVATE -Wall -Wextra -Os)
target_link_libraries(linux-loader Gint::Gint)

generate_g3a(TARGET linux-loader OUTPUT "LINUX.G3A"
  NAME "Linux" ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png)
