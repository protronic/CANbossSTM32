# Fremdquellen mit festem Stand. Nichts davon liegt im Repository; beim ersten
# Konfigurieren wird es nach build/_deps geladen (Netzzugang noetig).
# Alle Abhaengigkeiten liegen ausserhalb des Build-Ordners der Voreinstellung, damit
# Debug und Release sie gemeinsam nutzen.
set(FETCHCONTENT_BASE_DIR ${CMAKE_SOURCE_DIR}/build/_deps CACHE PATH "")
include(FetchContent)

set(DEMO_LVGL_REV         ce1164bd32943dfded9e3d71e80b7959fdf90c27) # protronic/lvgl master (10.0.0-dev)
set(DEMO_CANOPENNODE_REV  dabfecd63b2a9f02a92647f3388ac80d8743fa96) # protronic/canopennode master
set(DEMO_CANOPENSTM32_REV 64f80da601acb1e0bdc54203d17d3ede5b3974e4) # protronic/CANopenSTM32 master
set(DEMO_CANOPENLINUX_REV f1348d4072cdabea4c3435a13c721ac29ab4cc91) # protronic/CANopenLinux master
set(DEMO_STM32CUBEH5_REV  49b6483dbcea4d4af919226f91f67aa3bc9e9185) # STMicroelectronics/STM32CubeH5 main

FetchContent_Declare(lvgl
    URL https://github.com/protronic/lvgl/archive/${DEMO_LVGL_REV}.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP ON)
FetchContent_Declare(canopennode
    URL https://github.com/protronic/canopennode/archive/${DEMO_CANOPENNODE_REV}.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    SOURCE_SUBDIR _none)
FetchContent_Declare(canopenstm32
    URL https://github.com/protronic/CANopenSTM32/archive/${DEMO_CANOPENSTM32_REV}.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    SOURCE_SUBDIR _none)
FetchContent_Declare(canopenlinux
    URL https://github.com/protronic/CANopenLinux/archive/${DEMO_CANOPENLINUX_REV}.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    SOURCE_SUBDIR _none)

# LVGL ueber dessen eigenes CMake, ohne Beispiele, Demos und ThorVG
if(NOT DEFINED DEMO_LV_CONF_PATH)
    set(DEMO_LV_CONF_PATH ${CMAKE_SOURCE_DIR}/Core/Inc/lv_conf.h)
endif()
set(LV_BUILD_CONF_PATH ${DEMO_LV_CONF_PATH} CACHE PATH "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
set(LV_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
set(LV_USE_FIND_PACKAGE OFF CACHE BOOL "" FORCE)
set(LV_USE_PKG_CONFIG OFF CACHE BOOL "" FORCE)
set(LV_FETCH_DEPENDENCIES OFF CACHE BOOL "" FORCE)

# Nativer Port (native/CMakeLists.txt): SocketCAN-Treiber statt STM32-Treiber, kein STM32CubeH5
if(DEMO_NATIVE)
    FetchContent_MakeAvailable(lvgl canopennode canopenlinux)
    return()
endif()

FetchContent_MakeAvailable(lvgl canopennode canopenstm32)

set(STM32CUBEH5_DIR ${FETCHCONTENT_BASE_DIR}/stm32cubeh5)
execute_process(
    COMMAND ${CMAKE_COMMAND}
        -DDEST=${STM32CUBEH5_DIR}
        -DREPO=https://github.com/STMicroelectronics/STM32CubeH5.git
        -DREV=${DEMO_STM32CUBEH5_REV}
        -P ${CMAKE_CURRENT_LIST_DIR}/fetch_stm32cubeh5.cmake
    RESULT_VARIABLE fetch_result)
if(NOT fetch_result EQUAL 0)
    message(FATAL_ERROR "STM32CubeH5 konnte nicht geladen werden")
endif()
