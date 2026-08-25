# Set the minimum version of CMake that can be used
cmake_minimum_required(VERSION 3.20)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(CMAKE_C_COMPILER_FORCED TRUE)
set(CMAKE_CXX_COMPILER_FORCED TRUE)

# Set target definition variables required by the toolchain file
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/target.cmake)

# Set the toolchain file for cross-compilation
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/gcc-arm-none-eabi.cmake)

# Project definition
project(STM32F103USB_CDC)

# Enable CMake support for ASM and C/CPP languages
enable_language(C ASM)

set(PROJECT_NAME STM32F103USB_CDC)

# Create an executable object type
add_executable(${PROJECT_NAME})

# Include additional CMake files for flags, components, and files
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/flags.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/components.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/files.cmake)

# Add sources to executable/library
target_sources(${PROJECT_NAME} PRIVATE
  # User defined sources
)

# Add include directories
target_include_directories(${PROJECT_NAME} PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/Inc"
  "${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32F1xx_HAL_Driver/Inc"
  "${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32F1xx_HAL_Driver/Inc/Legacy"
  "${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Device/ST/STM32F1xx/Include"
  "${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Include"
  "${CMAKE_CURRENT_SOURCE_DIR}/USB_DEVICE/App"
  "${CMAKE_CURRENT_SOURCE_DIR}/USB_DEVICE/Target"
  "${CMAKE_CURRENT_SOURCE_DIR}/Middlewares/ST/STM32_USB_Device_Library/Core/Inc"
  "${CMAKE_CURRENT_SOURCE_DIR}/Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc"
)

# Add additional defined symbols
target_compile_definitions(${PROJECT_NAME} PRIVATE
  USE_HAL_DRIVER
  STM32F103xB
)

# Linker options
target_link_options(${PROJECT_NAME} PRIVATE 
  # User defined linker options
)

# Add additional linker search directories
target_link_directories(${PROJECT_NAME} PRIVATE
  # Add additional linker search directories here
)

# Add additional linker libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
  # Add additional linker libraries here
)

# Get toolchain bin directory to ensure full path for arm-none-eabi-objcopy
get_filename_component(ARM_TOOLCHAIN_DIR "${CMAKE_C_COMPILER}" DIRECTORY)
set(ARM_OBJCOPY "${ARM_TOOLCHAIN_DIR}/arm-none-eabi-objcopy.exe")

# Path to STM32CubeProgrammer CLI
set(STM32_PROGRAMMER_CLI "C:/Program Files/STMicroelectronics/STM32Cube/STM32CubeProgrammer/bin/STM32_Programmer_CLI.exe")

# Generate Intel HEX file and automatically program via ST-LINK post-build
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
  COMMAND "${ARM_OBJCOPY}" -O ihex $<TARGET_FILE:${PROJECT_NAME}> $<TARGET_FILE_DIR:${PROJECT_NAME}>/${PROJECT_NAME}.hex
  COMMAND "${STM32_PROGRAMMER_CLI}" -c port=SWD mode=UR -w $<TARGET_FILE_DIR:${PROJECT_NAME}>/${PROJECT_NAME}.hex 0x08000000 -v -rst
  COMMENT "Generating ${PROJECT_NAME}.hex and automatically programming target via ST-LINK..."
)

# Optional standalone flash target
add_custom_target(flash
  COMMAND "${STM32_PROGRAMMER_CLI}" -c port=SWD mode=UR -w $<TARGET_FILE_DIR:${PROJECT_NAME}>/${PROJECT_NAME}.hex 0x08000000 -v -rst
  DEPENDS ${PROJECT_NAME}
  COMMENT "Uploading ${PROJECT_NAME}.hex via ST-LINK..."
)



