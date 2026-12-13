# This CMake file is barebones and cobbled together on purpose

cmake_minimum_required(VERSION 4.0)

project(AoC2026 LANGUAGES C)

add_executable(aoc2026 
  src/main.c
  src/files.c
  src/day01.c src/day02.c src/day03.c src/day04.c
  src/day05.c src/day06.c src/day07.c src/day08.c
  src/day09.c src/day10.c src/day11.c src/day12.c
)

target_compile_options(aoc2026 PRIVATE -O3 -march=native)
target_link_options(aoc2026 PRIVATE -lm)
