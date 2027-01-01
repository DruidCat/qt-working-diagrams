# Тесты «Ментора»: диспетчер юнит-подборок.
# Автономный прогон: cmake -S tests -B build-t && cmake --build build-t
#                    ctest --test-dir build-t --output-on-failure
# Из корня приложения: cmake -DMENTOR_TESTS=ON (по умолчанию выключен).
cmake_minimum_required(VERSION 3.14)
project(mentor_tests LANGUAGES CXX)

enable_testing()

add_subdirectory(cpp)
