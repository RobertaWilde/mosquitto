# Install script for directory: /home/dev/feedback/uid69558

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/usr/local")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Install shared libraries without execute permission?
if(NOT DEFINED CMAKE_INSTALL_SO_NO_EXE)
  set(CMAKE_INSTALL_SO_NO_EXE "1")
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

# Set path to fallback-tool for dependency-resolution.
if(NOT DEFINED CMAKE_OBJDUMP)
  set(CMAKE_OBJDUMP "/usr/bin/objdump")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/dev/feedback/uid69558/build-verify/libcommon/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/dev/feedback/uid69558/build-verify/lib/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/dev/feedback/uid69558/build-verify/client/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/dev/feedback/uid69558/build-verify/src/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/dev/feedback/uid69558/build-verify/apps/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/dev/feedback/uid69558/build-verify/plugins/cmake_install.cmake")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/etc/mosquitto" TYPE FILE RENAME "mosquitto.conf.example" FILES "/home/dev/feedback/uid69558/mosquitto.conf")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/etc/mosquitto" TYPE FILE FILES
    "/home/dev/feedback/uid69558/aclfile.example"
    "/home/dev/feedback/uid69558/pskfile.example"
    "/home/dev/feedback/uid69558/pwfile.example"
    )
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/pkgconfig" TYPE FILE FILES "/home/dev/feedback/uid69558/build-verify/libmosquitto.pc")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/pkgconfig" TYPE FILE FILES "/home/dev/feedback/uid69558/build-verify/libmosquittopp.pc")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include" TYPE FILE FILES
    "/home/dev/feedback/uid69558/include/mosquitto.h"
    "/home/dev/feedback/uid69558/include/mosquitto_broker.h"
    "/home/dev/feedback/uid69558/include/mosquitto_plugin.h"
    "/home/dev/feedback/uid69558/include/mosquittopp.h"
    "/home/dev/feedback/uid69558/include/mqtt_protocol.h"
    )
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/mosquitto" TYPE FILE FILES
    "/home/dev/feedback/uid69558/include/mosquitto/broker.h"
    "/home/dev/feedback/uid69558/include/mosquitto/broker_control.h"
    "/home/dev/feedback/uid69558/include/mosquitto/broker_plugin.h"
    "/home/dev/feedback/uid69558/include/mosquitto/defs.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libcommon.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libcommon_base64.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libcommon_cjson.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libcommon_file.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libcommon_memory.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libcommon_password.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libcommon_properties.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libcommon_random.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libcommon_string.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libcommon_time.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libcommon_topic.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libcommon_utf8.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_auth.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_callbacks.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_connect.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_create_delete.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_helpers.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_loop.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_message.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_options.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_publish.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_socks.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_subscribe.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_tls.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_unsubscribe.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquitto_will.h"
    "/home/dev/feedback/uid69558/include/mosquitto/libmosquittopp.h"
    "/home/dev/feedback/uid69558/include/mosquitto/mqtt_protocol.h"
    )
endif()

string(REPLACE ";" "\n" CMAKE_INSTALL_MANIFEST_CONTENT
       "${CMAKE_INSTALL_MANIFEST_FILES}")
if(CMAKE_INSTALL_LOCAL_ONLY)
  file(WRITE "/home/dev/feedback/uid69558/build-verify/install_local_manifest.txt"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
endif()
if(CMAKE_INSTALL_COMPONENT)
  if(CMAKE_INSTALL_COMPONENT MATCHES "^[a-zA-Z0-9_.+-]+$")
    set(CMAKE_INSTALL_MANIFEST "install_manifest_${CMAKE_INSTALL_COMPONENT}.txt")
  else()
    string(MD5 CMAKE_INST_COMP_HASH "${CMAKE_INSTALL_COMPONENT}")
    set(CMAKE_INSTALL_MANIFEST "install_manifest_${CMAKE_INST_COMP_HASH}.txt")
    unset(CMAKE_INST_COMP_HASH)
  endif()
else()
  set(CMAKE_INSTALL_MANIFEST "install_manifest.txt")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  file(WRITE "/home/dev/feedback/uid69558/build-verify/${CMAKE_INSTALL_MANIFEST}"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
endif()
