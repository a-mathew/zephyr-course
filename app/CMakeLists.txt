cmake_minimum_required(VERSION 3.20.0)

list(APPEND ZEPHYR_EXTRA_MODULES ${CMAKE_CURRENT_SOURCE_DIR}/../led_sensor_module)
find_package(Zephyr REQUIRED)
project(my_zephyr_app)
target_sources(app PRIVATE src/main.cpp src/sensor_shell.c)

