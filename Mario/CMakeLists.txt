cmake_minimum_required(VERSION 3.20)

project(Mario
    LANGUAGES C CXX ASM
)

# -----------------------------------------------------------------------------
# Configuration
# -----------------------------------------------------------------------------

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(cmake/MarioTarget.cmake)

# -----------------------------------------------------------------------------
# Sources
# -----------------------------------------------------------------------------

file(GLOB MY_SOURCES    "sources/app/*.c"
                        "sources/app/*.cpp"
                        "sources/game/src/*.c"
                        "sources/game/src/*.cpp"
                        "sources/common/src/*.c"
                        "sources/common/src/*.cpp"
                        "sources/drivers/src/*.c"
                        "sources/drivers/src/*.cpp"
                        "sources/platform/src/*.c"
                        "sources/platform/src/*.cpp"
                        "sources/thirdparty/src/*.c")

list(APPEND MY_SOURCES
    ${CMAKE_SOURCE_DIR}/sources/platform/src/startup_stm32f446retx.s
)

# -----------------------------------------------------------------------------
# Target
# -----------------------------------------------------------------------------

add_executable(${PROJECT_NAME}.elf 
    ${MY_SOURCES}
)

mario_configure_target(${PROJECT_NAME}.elf)

# -----------------------------------------------------------------------------
# Output files
# -----------------------------------------------------------------------------

add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD

    # Size
    COMMAND ${CMAKE_SIZE}
            $<TARGET_FILE:${PROJECT_NAME}.elf>

    # HEX
    COMMAND ${CMAKE_OBJCOPY}
            -O ihex
            $<TARGET_FILE:${PROJECT_NAME}.elf>
            ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.hex

    # Assembly listing
    COMMAND ${CMAKE_OBJDUMP}
            -h -S
            $<TARGET_FILE:${PROJECT_NAME}.elf>
            > ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.list

    COMMENT "Generating HEX and assembly listing"
)

# -----------------------------------------------------------------------------
# Defence tests (built only on demand, see defence/README.md)
# -----------------------------------------------------------------------------

add_subdirectory(defence EXCLUDE_FROM_ALL)
