# -----------------------------------------------------------------------------
# Common settings for every firmware image built in this project
# (the game itself and the defence tests).
# -----------------------------------------------------------------------------

set(MARIO_LINKER_SCRIPT
    ${CMAKE_SOURCE_DIR}/sources/platform/src/STM32F446RETX_FLASH.ld
)

set(MARIO_CHECK_SYMBOLS_SCRIPT
    ${CMAKE_SOURCE_DIR}/cmake/check_elf_symbols.py
)

# Runs the symbol check on every host OS
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)

# Max stack frame of a single function, in bytes
set(MARIO_MAX_STACK_FRAME 512)

# -----------------------------------------------------------------------------
# Applies all settings to TARGET and adds the forbidden symbols check.
#
# The check of paths to abort is valid only for optimized code, so outside
# a Release configuration TARGET gets a twin image <name>_o2check built from
# the same sources with Release flags. The twin is built before TARGET and
# fails the build exactly like a Release build would.
# -----------------------------------------------------------------------------
function(mario_configure_target TARGET)

    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        mario_apply_settings(${TARGET} CONFIG)
        mario_add_symbol_check(${TARGET} "")
        return()
    endif()

    mario_apply_settings(${TARGET} CONFIG)
    mario_add_symbol_check(${TARGET} --skip-optimized-rules)

    string(REGEX REPLACE "\\.elf$" "" TARGET_BASE ${TARGET})
    set(TWIN ${TARGET_BASE}_o2check)

    get_target_property(TARGET_SOURCES ${TARGET} SOURCES)
    add_executable(${TWIN} EXCLUDE_FROM_ALL ${TARGET_SOURCES})
    set_target_properties(${TWIN} PROPERTIES SUFFIX ".elf")

    mario_apply_settings(${TWIN} RELEASE)
    mario_add_symbol_check(${TWIN} "")

    add_dependencies(${TARGET} ${TWIN})

endfunction()

# -----------------------------------------------------------------------------
# Compiler and linker settings.
# OPTIMIZATION: CONFIG follows the build configuration, RELEASE forces Release flags.
# -----------------------------------------------------------------------------
function(mario_apply_settings TARGET OPTIMIZATION)

    if(OPTIMIZATION STREQUAL "RELEASE")
        set(OPTIMIZATION_FLAGS -O2)
        set(OPTIMIZATION_DEFINITIONS "")
    else()
        set(OPTIMIZATION_FLAGS
            $<$<CONFIG:Debug>:-O0 -g3>
            $<$<CONFIG:Release>:-O2 -g3>
        )
        set(OPTIMIZATION_DEFINITIONS
            $<$<CONFIG:Debug>:DEBUG>
        )
    endif()

    set_target_properties(${TARGET} PROPERTIES
        C_STANDARD 11
        C_EXTENSIONS ON
        CXX_STANDARD 23
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )

    # -------------------------------------------------------------------------
    # Compiler
    # -------------------------------------------------------------------------
    target_compile_options(${TARGET} PRIVATE

        # MCU
        -mcpu=cortex-m4
        -mthumb

        # FPU
        -mfpu=fpv4-sp-d16
        -mfloat-abi=hard

        # C++ without hidden runtime: no exceptions, no RTTI,
        # no thread-safe guards around function-local statics
        $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
        $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
        $<$<COMPILE_LANGUAGE:CXX>:-fno-threadsafe-statics>

        # Warnings
        -Wall
        -Wextra
        -Wdouble-promotion
        -Wfloat-conversion
        $<$<COMPILE_LANGUAGE:C>:-Werror=override-init>
        -Werror=switch
        #-Wshadow

        # C++ only: rules that new C++ code has to follow from the start
        $<$<COMPILE_LANGUAGE:CXX>:-Werror=suggest-override>
        $<$<COMPILE_LANGUAGE:CXX>:-Werror=overloaded-virtual>
        $<$<COMPILE_LANGUAGE:CXX>:-Werror=non-virtual-dtor>
        $<$<COMPILE_LANGUAGE:CXX>:-Werror=extra-semi>
        $<$<COMPILE_LANGUAGE:CXX>:-Werror=zero-as-null-pointer-constant>
        $<$<COMPILE_LANGUAGE:CXX>:-Werror=unused-result>

        # C++ only: a named return value that is copied instead of built in place
        $<$<COMPILE_LANGUAGE:CXX>:-Wnrvo>

        # Too big stack frame of a single function is an error
        -Werror=stack-usage=${MARIO_MAX_STACK_FRAME}

        # Debug / Release
        ${OPTIMIZATION_FLAGS}
    )

    target_compile_definitions(${TARGET} PRIVATE
        ${OPTIMIZATION_DEFINITIONS}
    )

    # Own headers
    target_include_directories(${TARGET} PRIVATE
        ${CMAKE_SOURCE_DIR}/sources/app/inc
        ${CMAKE_SOURCE_DIR}/sources/game/inc
        ${CMAKE_SOURCE_DIR}/sources/common/inc
        ${CMAKE_SOURCE_DIR}/sources/drivers/inc
        ${CMAKE_SOURCE_DIR}/sources/platform/inc
        ${CMAKE_SOURCE_DIR}/sources/thirdparty/inc
    )

    # External/system headers: CMSIS, STM32 device headers, LL.
    # Marked as SYSTEM so clangd/compiler treats them as system headers.
    target_include_directories(${TARGET} SYSTEM PRIVATE
        ${CMAKE_SOURCE_DIR}/third_party/CMSIS
        ${CMAKE_SOURCE_DIR}/third_party/Device
        ${CMAKE_SOURCE_DIR}/third_party/Device/LowLayer
    )

    # -------------------------------------------------------------------------
    # Linker
    # -------------------------------------------------------------------------
    target_link_options(${TARGET} PRIVATE

        -mcpu=cortex-m4
        -mthumb
        -mfpu=fpv4-sp-d16
        -mfloat-abi=hard

        -T${MARIO_LINKER_SCRIPT}

        --specs=nano.specs
        --specs=nosys.specs

        -Wl,--gc-sections
        -Wl,-Map=$<TARGET_FILE_DIR:${TARGET}>/$<TARGET_FILE_BASE_NAME:${TARGET}>.map

        # Any heap allocation ends with "undefined reference to __wrap_malloc" (or similar)
        -Wl,--wrap=malloc
        -Wl,--wrap=calloc
        -Wl,--wrap=realloc
        -Wl,--wrap=free
        -Wl,--wrap=_malloc_r
        -Wl,--wrap=_calloc_r
        -Wl,--wrap=_realloc_r
        -Wl,--wrap=_free_r

        -static
        -Wl,--start-group
        -lc
        -lm
        -Wl,--end-group
    )

    set_property(TARGET ${TARGET} APPEND PROPERTY LINK_DEPENDS ${MARIO_LINKER_SCRIPT})

endfunction()

# -----------------------------------------------------------------------------
# Forbidden symbols check, runs right after linking.
# SCRIPT_OPTIONS: empty or --skip-optimized-rules
# -----------------------------------------------------------------------------
function(mario_add_symbol_check TARGET SCRIPT_OPTIONS)

    add_custom_command(TARGET ${TARGET} POST_BUILD
        COMMAND ${Python3_EXECUTABLE} ${MARIO_CHECK_SYMBOLS_SCRIPT}
                ${SCRIPT_OPTIONS}
                ${CMAKE_NM}
                $<TARGET_FILE:${TARGET}>
                $<TARGET_OBJECTS:${TARGET}>
        COMMENT "Checking ${TARGET} for forbidden symbols"
        COMMAND_EXPAND_LISTS
        VERBATIM
    )

    # Changed rules have to be checked again on an image that is already linked
    set_property(TARGET ${TARGET} APPEND PROPERTY LINK_DEPENDS ${MARIO_CHECK_SYMBOLS_SCRIPT})

endfunction()
