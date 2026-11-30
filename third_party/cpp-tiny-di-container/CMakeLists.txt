cmake_minimum_required(VERSION 3.20)

# Vendored snapshot of cpp-tiny-di-container (library targets only).
# See VENDORED.md for the origin and update instructions.

find_package(Threads REQUIRED)

add_library(cpp-tiny-di-container INTERFACE)
add_library(tiny_di::container ALIAS cpp-tiny-di-container)
target_include_directories(cpp-tiny-di-container INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(cpp-tiny-di-container INTERFACE cxx_std_17)

add_library(cpp-tiny-di-async INTERFACE)
add_library(tiny_di::async ALIAS cpp-tiny-di-async)
target_link_libraries(cpp-tiny-di-async INTERFACE tiny_di::container Threads::Threads)

add_library(cpp-tiny-di-composition-root STATIC src/CompositionRoot.cpp)
add_library(tiny_di::composition_root ALIAS cpp-tiny-di-composition-root)
target_link_libraries(cpp-tiny-di-composition-root PUBLIC tiny_di::container)
set_target_properties(cpp-tiny-di-composition-root PROPERTIES CXX_EXTENSIONS OFF)
