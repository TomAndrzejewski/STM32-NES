# -----------------------------------------------------------------------------
# Defence tests: every file in tests/ is a separate firmware image built with
# exactly the same settings as the game. Run them with defence/run.sh.
# -----------------------------------------------------------------------------

file(GLOB DEFENCE_TESTS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")

foreach(TEST_FILE ${DEFENCE_TESTS})
    get_filename_component(TEST_NAME ${TEST_FILE} NAME_WE)
    set(TEST_TARGET defence_${TEST_NAME})

    add_executable(${TEST_TARGET} EXCLUDE_FROM_ALL
        ${TEST_FILE}
        ${CMAKE_SOURCE_DIR}/sources/platform/src/startup_stm32f446retx.s
        ${CMAKE_SOURCE_DIR}/sources/platform/src/syscalls.c
        ${CMAKE_SOURCE_DIR}/sources/platform/src/sysmem.c
        ${CMAKE_SOURCE_DIR}/sources/platform/src/CppRuntime.cpp
        ${CMAKE_SOURCE_DIR}/sources/platform/src/BoardAssert.cpp
        ${CMAKE_SOURCE_DIR}/sources/platform/src/printf_logger.cpp
    )

    set_target_properties(${TEST_TARGET} PROPERTIES SUFFIX ".elf")

    mario_configure_target(${TEST_TARGET})
endforeach()
