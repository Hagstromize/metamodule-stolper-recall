cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED METAMODULE_SDK_DIR)
  if(DEFINED ENV{METAMODULE_SDK_DIR})
    set(METAMODULE_SDK_DIR "$ENV{METAMODULE_SDK_DIR}")
  else()
    set(METAMODULE_SDK_DIR "${CMAKE_CURRENT_LIST_DIR}/../metamodule-plugin-sdk")
  endif()
endif()
include(${METAMODULE_SDK_DIR}/plugin.cmake)

project(StolperRecall VERSION 0.3.1 LANGUAGES C CXX ASM)

add_library(StolperRecall STATIC src/plugin.cc)
target_include_directories(StolperRecall PRIVATE src)
set_property(TARGET StolperRecall PROPERTY CXX_STANDARD 20)

if(NOT DEFINED INSTALL_DIR)
  set(INSTALL_DIR ${CMAKE_CURRENT_LIST_DIR}/metamodule-plugins)
endif()

create_plugin(
  SOURCE_LIB    StolperRecall
  PLUGIN_NAME   StolperRecall
  PLUGIN_JSON   ${CMAKE_CURRENT_LIST_DIR}/plugin.json
  SOURCE_ASSETS ${CMAKE_CURRENT_LIST_DIR}/assets
  DESTINATION   ${INSTALL_DIR}
)
