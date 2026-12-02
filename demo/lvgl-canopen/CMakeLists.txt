cmake_minimum_required(VERSION 3.24)

project(lvgl-canopen-demo LANGUAGES C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

include(cmake/dependencies.cmake)

set(CUBE_DRIVERS ${STM32CUBEH5_DIR}/Drivers)
set(CUBE_DEVICE  ${CUBE_DRIVERS}/CMSIS/Device/ST/STM32H5xx)
set(CUBE_HAL     ${CUBE_DRIVERS}/STM32H5xx_HAL_Driver)
set(CUBE_BSP     ${CUBE_DRIVERS}/BSP)

# --- ST: Device, HAL, BSP (Fremdcode, ohne zusaetzliche Warnungen) ----------
set(HAL_MODULES
    "" cortex dma dma_ex dma2d exti fdcan flash flash_ex gpio i2c i2c_ex icache
    ltdc ltdc_ex pwr pwr_ex rcc rcc_ex tim tim_ex)
set(HAL_SOURCES)
foreach(module IN LISTS HAL_MODULES)
    if(module STREQUAL "")
        list(APPEND HAL_SOURCES ${CUBE_HAL}/Src/stm32h5xx_hal.c)
    else()
        list(APPEND HAL_SOURCES ${CUBE_HAL}/Src/stm32h5xx_hal_${module}.c)
    endif()
endforeach()

add_library(stm32 OBJECT
    ${CUBE_DEVICE}/Source/Templates/gcc/startup_stm32h5f5xx.s
    ${CUBE_DEVICE}/Source/Templates/system_stm32h5xx.c
    ${HAL_SOURCES}
    ${CUBE_BSP}/STM32H5F5J-DK/stm32h5f5j_discovery.c
    ${CUBE_BSP}/STM32H5F5J-DK/stm32h5f5j_discovery_bus.c
    ${CUBE_BSP}/STM32H5F5J-DK/stm32h5f5j_discovery_lcd.c
    ${CUBE_BSP}/STM32H5F5J-DK/stm32h5f5j_discovery_ts.c
    ${CUBE_BSP}/Components/st1633i/st1633i.c
    ${CUBE_BSP}/Components/st1633i/st1633i_reg.c)
target_compile_definitions(stm32 PUBLIC STM32H5F5xx USE_HAL_DRIVER)
target_include_directories(stm32 PUBLIC
    Core/Inc
    ${CUBE_DRIVERS}/CMSIS/Include
    ${CUBE_DEVICE}/Include
    ${CUBE_HAL}/Inc
    ${CUBE_BSP}/STM32H5F5J-DK)

# --- CANopenNode (protronic/canopennode) mit STM32-Treiber (protronic/CANopenSTM32)
set(CANOPEN_DRIVER ${canopenstm32_SOURCE_DIR}/CANopenNode_STM32)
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
    ${CANOPEN_DRIVER}/CO_app_STM32.c
    ${CANOPEN_DRIVER}/CO_driver_STM32.c
    od/OD.c)
target_compile_definitions(canopen PUBLIC CO_DRIVER_CUSTOM)
target_include_directories(canopen PUBLIC
    ${canopennode_SOURCE_DIR}
    ${CANOPEN_DRIVER}
    od)
target_link_libraries(canopen PUBLIC stm32)

# --- LVGL (protronic/lvgl), Ziel "lvgl" aus dessen CMake -------------------
target_link_libraries(lvgl PUBLIC stm32)

# --- Demo ---------------------------------------------------------------------
add_executable(${PROJECT_NAME}
    Core/Src/main.c
    Core/Src/board_can.c
    Core/Src/stm32h5xx_it.c
    Core/Src/syscalls.c
    App/app_canopen.c
    App/demo_io.c
    App/lv_port.c
    App/ui.c
    App/ui_font_16.c
    App/ui_font_22.c
    od/meta.c
    App/meta_lvgl_nomenu.c # od/meta_lvgl.c ohne Menueteil
    $<TARGET_OBJECTS:stm32>
    $<TARGET_OBJECTS:canopen>)
target_include_directories(${PROJECT_NAME} PRIVATE App)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
target_link_libraries(${PROJECT_NAME} PRIVATE stm32 canopen lvgl)
target_link_options(${PROJECT_NAME} PRIVATE
    -T${CMAKE_SOURCE_DIR}/STM32H5F5LJ_FLASH.ld
    -Wl,-Map=${PROJECT_NAME}.map)
set_target_properties(${PROJECT_NAME} PROPERTIES
    LINK_DEPENDS ${CMAKE_SOURCE_DIR}/STM32H5F5LJ_FLASH.ld)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.bin)
