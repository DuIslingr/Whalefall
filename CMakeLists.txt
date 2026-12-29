# SPDX-License-Identifier: GPL-3.0-or-later
# Xenoblade Chronicles X: Definitive Edition on Meridian. scripts/link.sh runs this after the game's own code was translated and compiled (build/lib).
cmake_minimum_required(VERSION 3.25)
project(xcx_port C CXX)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
set(MERIDIAN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/meridian" CACHE PATH "The Meridian repository")
set(GAME_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/build/lib" CACHE PATH "The folder of nxmod_*.a that scripts/compile.sh made")
set(GAME_EXEFS "${CMAKE_CURRENT_SOURCE_DIR}/dump/exefs" CACHE PATH "Where the program looks for the game's modules without --exefs")
add_subdirectory("${MERIDIAN_DIR}" meridian)
nxrt_add_game(xcx_boot NO_MAIN LIBRARIES "${GAME_LIBRARIES}"
  SOURCES src/xcx_boot.cpp src/xcxns2/xcxns2_game.cpp)
target_include_directories(xcx_boot PRIVATE src)
target_compile_definitions(xcx_boot PRIVATE XCX_DEFAULT_EXEFS="${GAME_EXEFS}" UNICODE _UNICODE)
target_compile_options(xcx_boot PRIVATE -w)
target_link_libraries(xcx_boot PRIVATE nxrt_monolith)
