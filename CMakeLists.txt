cmake_minimum_required(VERSION 3.20)

project(arfcomsim)

include_directories("libsecalc/")

file(GLOB SRC_LIBSECALC "libsecalc/*.c")
file(GLOB SRC_ARFSECP "arfsecp/*.c")

add_library(secalc STATIC ${SRC_LIBSECALC})

add_executable(arfsecp ${SRC_ARFSECP})
target_link_libraries(arfsecp secalc m)

