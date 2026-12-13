# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(SmartRise_POC C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(SmartRise_POC SmartRise_POC.cpp 
                SmartRise.cpp
                Beacon.cpp
                HttpServer.cpp
                oled/i2c_bus.cpp
                oled/ssd1306.cpp
                storage/ConfigStorage.cpp
)

pico_set_program_name(SmartRise_POC "SmartRise_POC")
pico_set_program_version(SmartRise_POC "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(SmartRise_POC 1)
pico_enable_stdio_usb(SmartRise_POC 0)

# Add the standard library to the build
target_link_libraries(SmartRise_POC
        pico_stdlib
        pico_btstack_ble
        pico_btstack_cyw43
        pico_cyw43_arch_lwip_threadsafe_background
        hardware_i2c)

# Add the standard include files to the build
target_include_directories(SmartRise_POC PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/oled
)

# Add any user requested libraries
target_link_libraries(SmartRise_POC 
        
        )

pico_add_extra_outputs(SmartRise_POC)

