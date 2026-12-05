cmake_minimum_required(VERSION 3.25)
project(xenon_bridge_xex_probe C)

if(NOT DEFINED PLUGIN_BASE OR PLUGIN_BASE STREQUAL "")
  message(FATAL_ERROR "Set PLUGIN_BASE to an unused 4 KiB-aligned system-plugin address")
endif()

add_library(xenon_bridge_probe OBJECT plugin_probe.c)
xsdk_add_plugin(xenon_bridge_probe BASE "${PLUGIN_BASE}")
