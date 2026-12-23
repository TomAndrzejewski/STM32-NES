# -----------------------------------------------------------------------------
# Common settings for every firmware image built in this project
# (the game itself and the defence tests).
# -----------------------------------------------------------------------------

set(MARIO_LINKER_SCRIPT
    ${CMAKE_SOURCE_DIR}/sources/platform/src/STM32F446RETX_FLASH.ld
)

set(MARIO_CHECK_SYMBOLS_SCRIPT
    ${CMAKE_SOURCE_DIR}/cmake/check_elf_symbols.sh
)

# Max stack frame of a single function, in bytes (whole MSP stack is 1 KB)
set(MARIO_MAX_STACK_FRAME 512)

function(mario_configure_target TARGET)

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

        # Too big stack frame of a single function is an error
        -Werror=stack-usage=${MARIO_MAX_STACK_FRAME}

        # Debug / Release
        $<$<CONFIG:Debug>:-O0 -g3>
        $<$<CONFIG:Release>:-O2>
    )

    target_compile_definitions(${TARGET} PRIVATE
        $<$<CONFIG:Debug>:DEBUG>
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
        ${CMAKE_SOURCE_DIR}/ThirdParty/CMSIS
        ${CMAKE_SOURCE_DIR}/ThirdParty/Device
        ${CMAKE_SOURCE_DIR}/ThirdParty/Device/LowLayer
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

    # -------------------------------------------------------------------------
    # Forbidden symbols check, runs right after linking
    # -------------------------------------------------------------------------
    add_custom_command(TARGET ${TARGET} POST_BUILD
        COMMAND ${MARIO_CHECK_SYMBOLS_SCRIPT}
                ${CMAKE_NM}
                $<TARGET_FILE:${TARGET}>
                $<TARGET_OBJECTS:${TARGET}>
        COMMENT "Checking ${TARGET} for forbidden symbols"
        COMMAND_EXPAND_LISTS
        VERBATIM
    )

endfunction()
