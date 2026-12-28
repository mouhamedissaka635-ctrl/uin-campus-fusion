cmake_minimum_required(VERSION 3.20)
project(uincampus_bibliotheque LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Options d'avertissements communes (ET-03)
add_library(uincampus_options INTERFACE)
if(MSVC)
  target_compile_options(uincampus_options INTERFACE /W4 /permissive- /utf-8)
else()
  target_compile_options(uincampus_options INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
endif()

# Bibliothèque du module
add_library(uincampus_bibliotheque src/PersistanceBibliotheque.cpp)
target_include_directories(uincampus_bibliotheque PUBLIC include)
target_link_libraries(uincampus_bibliotheque PRIVATE uincampus_options)

# Programme de vérification (ET-30)
add_executable(verification app/verification.cpp)
target_link_libraries(verification PRIVATE uincampus_bibliotheque uincampus_options)

enable_testing()
add_test(NAME verification COMMAND verification)

# Application console 
add_executable(uin-bibliotheque app/main.cpp)
target_link_libraries(uin-bibliotheque PRIVATE uincampus_bibliotheque uincampus_options)
