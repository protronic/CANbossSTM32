# Nativer Port der Demo fuer Linux: dieselbe Oberflaeche (App/ui.c) und dasselbe
# Objektverzeichnis (od/) wie auf dem Board, LVGL in einem SDL-Fenster, CANopenNode
# ueber SocketCAN (protronic/CANopenLinux). Gebaut wird mit dem Compiler des Rechners:
#
#   cmake -S native -B build/native -G Ninja
#   cmake --build build/native
cmake_minimum_required(VERSION 3.24)

project(lvgl-canopen-demo-native LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

set(DEMO_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)

# Eigener Ordner fuer die Fremdquellen: LVGL wird hier fuer den Rechner uebersetzt,
# in build/_deps fuer das Board
set(DEMO_NATIVE ON)
set(FETCHCONTENT_BASE_DIR ${CMAKE_BINARY_DIR}/_deps CACHE PATH "")
set(DEMO_LV_CONF_PATH ${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h)
include(${DEMO_DIR}/cmake/dependencies.cmake)

find_package(SDL2 REQUIRED)

# --- CANopenNode (protronic/canopennode) mit SocketCAN-Treiber (protronic/CANopenLinux)
add_library(canopen OBJECT
    ${canopennode_SOURCE_DIR}/CANopen.c
    ${canopennode_SOURCE_DIR}/301/CO_Emergency.c
    ${canopennode_SOURCE_DIR}/301/CO_HBconsumer.c
    ${canopennode_SOURCE_DIR}/301/CO_NMT_Heartbeat.c
    ${canopennode_SOURCE_DIR}/301/CO_ODinterface.c
    ${canopennode_SOURCE_DIR}/301/CO_PDO.c
    ${canopennode_SOURCE_DIR}/301/CO_SDOserver.c
    ${canopennode_SOURCE_DIR}/301/CO_SYNC.c
    ${canopennode_SOURCE_DIR}/301/CO_TIME.c
    ${canopennode_SOURCE_DIR}/301/CO_fifo.c
    ${canopennode_SOURCE_DIR}/301/CO_Node_Guarding.c
    ${canopennode_SOURCE_DIR}/301/CO_SDOclient.c
    ${canopennode_SOURCE_DIR}/301/crc16-ccitt.c
    ${canopennode_SOURCE_DIR}/303/CO_LEDs.c
    ${canopennode_SOURCE_DIR}/305/CO_LSSslave.c
    ${canopenlinux_SOURCE_DIR}/CO_driver.c
    ${canopenlinux_SOURCE_DIR}/CO_epoll_interface.c
    ${canopenlinux_SOURCE_DIR}/CO_error.c
    ${DEMO_DIR}/od/OD.c)
target_compile_definitions(canopen PUBLIC CO_DRIVER_CUSTOM CO_SINGLE_THREAD)
target_include_directories(canopen PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${canopennode_SOURCE_DIR}
    ${canopenlinux_SOURCE_DIR}
    ${DEMO_DIR}/od)

# --- LVGL (protronic/lvgl) mit dessen SDL-Treiber -----------------------------
target_include_directories(lvgl PUBLIC ${SDL2_INCLUDE_DIRS})
target_link_libraries(lvgl PUBLIC ${SDL2_LIBRARIES})

# --- Demo ---------------------------------------------------------------------
add_executable(${PROJECT_NAME}
    main.c
    app_canopen_linux.c
    board_sim.c
    lv_port_sdl.c
    ${DEMO_DIR}/App/demo_io.c
    ${DEMO_DIR}/App/ui.c
    ${DEMO_DIR}/App/ui_font_16.c
    ${DEMO_DIR}/App/ui_font_22.c
    ${DEMO_DIR}/od/meta.c
    ${DEMO_DIR}/App/meta_lvgl_nomenu.c # od/meta_lvgl.c ohne Menueteil
    $<TARGET_OBJECTS:canopen>)
# Der eigene Ordner steht vorn: stm32h5f5j_discovery.h ist hier der Ersatz fuer das BSP
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${DEMO_DIR}/App)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
target_link_libraries(${PROJECT_NAME} PRIVATE canopen lvgl)
