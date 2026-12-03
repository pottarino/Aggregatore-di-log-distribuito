cmake_minimum_required(VERSION 3.10)
project(Aggregatore C)

set(CMAKE_C_STANDARD 11)

# Ogni file sorgente ha il proprio main(): un eseguibile per ciascuno
add_executable(aggregatore src/aggregatore.c)

foreach(p produttore produttore_base produttore_fantasma produttore_lento produttore_malevolo produttore_veloce)
    add_executable(${p} src/${p}.c)
endforeach()
