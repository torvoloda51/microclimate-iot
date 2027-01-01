# Проект ESP-IDF v6.1.1 (ADR-009). Сборка: idf.py set-target esp32s3 && idf.py build
cmake_minimum_required(VERSION 3.22)
if(NOT DEFINED SDKCONFIG_DEFAULTS)
  set(SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults")
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(sgr_p1)
