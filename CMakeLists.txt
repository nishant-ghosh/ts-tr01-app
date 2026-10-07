# cmake --version on /tools/tropic is 3.23.2 as of 08/04/2025
cmake_minimum_required ( VERSION 3.18.4 )

# List of tools needed for build
set(REQUIRED_TOOLS
	git # needed for version parsing from TAG
	srec_cat # output format converter for Verilog
)

set(MISSING_TOOLS)
foreach(TOOL IN LISTS REQUIRED_TOOLS)
  # run find_program storing into the per-tool variable
  find_program(${TOOL} NAMES ${TOOL})

  # get the value via indirect expansion
  set(TOOL_PATH "${${TOOL}}")

  if(NOT TOOL_PATH OR TOOL_PATH STREQUAL "NOTFOUND")
    list(APPEND MISSING_TOOLS ${TOOL})
    message(STATUS "Tool NOT found: ${TOOL}")
  else()
    message(STATUS "Found tool: ${TOOL} -> ${TOOL_PATH}")
  endif()
endforeach()

if(MISSING_TOOLS)
  message(FATAL_ERROR "Missing required tools: ${MISSING_TOOLS}")
endif()

include(version.cmake)

###################################################################################################
# Variables
###################################################################################################

# select platform to compile
set (CSP umc55)  # Only support UMC55

set (TARGET_NAME "fw")
set (TARGET_DIR "app")                                  # Relative directory name where application is
set (TARGET_NAME "${TARGET_NAME}_${GIT_DESCRIBE_TEXT}") # Append version description to binary name

set (DIR_SW_ROOT ${CMAKE_CURRENT_SOURCE_DIR})           # Set root of SW build
set (DIR_MAIN ${DIR_SW_ROOT}/main)
set (DIR_API ${DIR_SW_ROOT}/main/api)
set (DIR_SDK ${DIR_SW_ROOT}/ts-tr01-sdk)
set (DIR_TEST ${DIR_SW_ROOT}/test)
set (DIR_UT ${DIR_SW_ROOT}/ut)

# Optimalization flags
#   - for full featured debug must be "-O0 -g"
#   - for size optimalization use "-Os"
set (OPT "-Os -g \
         -ffunction-sections \
         -fdata-sections \
         -fomit-frame-pointer")

# Target memory configuration (by default IRAM)
if(NOT DEFINED MEMORY)
    set (MEMORY "RAM")
endif()

if(${MEMORY} STREQUAL "ROM")
    # Target is ROM, this is unusual for FW, which belongs to IRAM
    set(LINKER_SCRIPT linker_script_rom.ld)
    set(TARGET_NAME "${TARGET_NAME}_rom")

elseif(${MEMORY} STREQUAL "RAM")
    # build to IRAM, this the default for mutable FW stored in FLASH
    set(LINKER_SCRIPT linker_script_ram.ld)

elseif(${MEMORY} STREQUAL "ALLIRAM")
    # link everything to IRAM, testing purposes, unlimited access to DRAM
    set(LINKER_SCRIPT linker_script_alliram.ld)
    set(TARGET_NAME "${TARGET_NAME}_iram")

elseif(${MEMORY} STREQUAL "ALLDRAM")
    # link everything to DRAM, testing purposes, unlimited access to IRAM
    set(LINKER_SCRIPT linker_script_alldram.ld)
    set(TARGET_NAME "${TARGET_NAME}_dram")

else()
    message(FATAL_ERROR "unknown MEMORY \"${MEMORY}\"")
endif()


###################################################################################################
# Message info print about the setup
###################################################################################################
message(STATUS "TARGET_NAME: ${TARGET_NAME}")
message(STATUS "DIR_SW_ROOT: ${DIR_SW_ROOT}")
message(STATUS "LINKER_SCRIPT: ${LINKER_SCRIPT}")
message(STATUS "CSP: ${CSP}")
message(STATUS "CSP: ${CSP_VERSION}")


###################################################################################################
# Defines
###################################################################################################

# Enable Get_Log_Req L2 Request LOG_* messages and set log level
add_definitions(
    -DTS_LOG_SPI=1
    -DTS_LOG_LEVEL=4
    -DDEBUG_BUFFER_SIZE=2048
)

###################################################################################################
# Project setup
###################################################################################################

# Configure toolchain and build SDK
include(${DIR_SDK}/sdk.cmake)

# Select target to build
set(TARGET ${TARGET_NAME}.elf)

project(${TARGET} C ASM) # must be placed after toolchain setup

add_subdirectory (${DIR_MAIN} ${TARGET_DIR})

target_link_libraries (${TARGET} PRIVATE ${SDK_TARGET} ${TESTS_TARGET})
target_link_libraries (${TARGET} PRIVATE -Wl,--gc-sections,-Bstatic,-L${DIR_CSP},-T${DIR_CSP}/${LINKER_SCRIPT},--print-memory-usage,-Map=${TARGET_NAME}.map)

# Option "-flto" == Link-time optimization reduce code size further
# needs to be set for both compile and link stages
target_compile_options(${TARGET} PRIVATE -flto)
target_link_options(${TARGET} PRIVATE -flto)

###################################################################################################
# Custom targets
###################################################################################################

# Create assembly file
add_custom_target(${TARGET_NAME}.s ALL
    DEPENDS ${TARGET}
    COMMAND ${CMAKE_OBJDUMP} -d -S -l ${TARGET_DIR}/${TARGET_NAME}.elf > ${TARGET_DIR}/${TARGET_NAME}.s
    COMMENT "Generating *.s file with source interleaving..."
)
add_dependencies(${TARGET_NAME}.s ${TARGET_NAME}.elf)

add_custom_target(${TARGET_NAME}_stripped.elf ALL
    DEPENDS ${TARGET_NAME}.s   # ensure .s is generated first from unstripped ELF
    COMMAND ${CMAKE_OBJCOPY} --strip-debug ${TARGET_DIR}/${TARGET_NAME}.elf ${TARGET_DIR}/${TARGET_NAME}_stripped.elf
    COMMENT "Creating stripped ELF for deployment..."
)

# Create hex file (byte oriented)
add_custom_target(${TARGET_NAME}.hex ALL
    DEPENDS ${TARGET}
    COMMAND ${CMAKE_OBJCOPY} -O verilog ${TARGET_DIR}/${TARGET_NAME}.elf ${TARGET_DIR}/${TARGET_NAME}.hex
    COMMENT "Generating hex file (per-byte)..."
)
add_dependencies(${TARGET_NAME}.hex ${TARGET_NAME}.elf)

# Converts hex to word oriented hex file (neded for RTL builder)
add_custom_target(${TARGET_NAME}.hex32 ALL
    DEPENDS ${TARGET_NAME}.hex
    COMMAND srec_cat ${TARGET_DIR}/${TARGET_NAME}.hex -VMem -byte-swap 4 -Line_Length 83 -o ${TARGET_DIR}/${TARGET_NAME}.hex32 -vmem 32
    COMMENT "Generating hex file (per-word) for ROM Verilog model..."
)

###################################################################################################
# Building documentation
###################################################################################################

option(BUILD_DOCS "Build documentation" OFF)

if(BUILD_DOCS)
    find_package(Doxygen)
    if(Doxygen_FOUND)
        add_subdirectory(docs)
        message(STATUS "Doxygen found, building docs")
    else()
        message(STATUS "Doxygen not found, not building docs")
    endif()
endif()
