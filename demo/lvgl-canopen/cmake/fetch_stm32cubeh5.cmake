# Holt aus STM32CubeH5 nur, was die Demo braucht: CMSIS-Core, die Komponente st1633i
# (Touch-Controller, liegt nur im Hauptrepository) und die vier Submodule mit
# Device-Header, HAL, Board-BSP und BSP-Common. Der Stand ist ueber den Commit des
# Hauptrepositorys festgelegt; ein vollstaendiger Klon waere rund 400 MB gross.
#
# Aufruf: cmake -DDEST=<Ordner> -DREPO=<URL> -DREV=<Commit> -P fetch_stm32cubeh5.cmake
find_package(Git REQUIRED)

function(git_run)
    execute_process(COMMAND ${GIT_EXECUTABLE} ${ARGN}
        WORKING_DIRECTORY ${DEST} RESULT_VARIABLE result)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "git ${ARGN} ist fehlgeschlagen (${result})")
    endif()
endfunction()

if(EXISTS ${DEST}/.fetched)
    file(READ ${DEST}/.fetched fetched)
    if(fetched STREQUAL REV)
        return()
    endif()
endif()

file(REMOVE_RECURSE ${DEST})
file(MAKE_DIRECTORY ${DEST})
git_run(init -q)
git_run(remote add origin ${REPO})
git_run(sparse-checkout set --no-cone
    /Drivers/CMSIS/Include
    /Drivers/CMSIS/LICENSE.txt
    /Drivers/BSP/Components/st1633i
    /LICENSE.md
    /.gitmodules)
git_run(fetch -q --depth 1 --filter=blob:none origin ${REV})
git_run(checkout -q FETCH_HEAD)
git_run(submodule update -q --init --depth 1
    Drivers/CMSIS/Device/ST/STM32H5xx
    Drivers/STM32H5xx_HAL_Driver
    Drivers/BSP/Components/Common
    Drivers/BSP/STM32H5F5J-DK)
file(WRITE ${DEST}/.fetched ${REV})
