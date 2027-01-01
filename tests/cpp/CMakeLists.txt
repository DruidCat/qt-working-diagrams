# Юнит-тесты ядра «Ментора» (QTest, без БД и GUI).
# Автономный проект: cmake -S tests/cpp -B build-t && cmake --build build-t
# Запуск: ctest --test-dir build-t или QT_QPA_PLATFORM=offscreen ./build-t/t_dcclass
# Подключается и из корня: cmake -DMENTOR_TESTS=ON (по умолчанию выключен).
cmake_minimum_required(VERSION 3.14)
project(t_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Test)

enable_testing()

# t_dcclass: чистые строковые и временные методы DCClass.
add_executable(t_dcclass
	t_dcclass.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../../src/dcclass.cpp
)
target_include_directories(t_dcclass PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../src)
target_link_libraries(t_dcclass PRIVATE Qt6::Core Qt6::Test)
add_test(NAME t_dcclass COMMAND t_dcclass)
