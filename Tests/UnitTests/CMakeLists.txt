#======================== Unit tests configuration ============================#
# Unit tests of Play module. Registered in module CMakeLists.txt by
# UnitTesting_AddPath() and created by UnitTesting_Generate() in "UnitTest"
# build (see EmBi_Platform/CMake/UnitTesting/README.md).

get_filename_component(PLAY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
get_filename_component(MCAL_DIR "${PLAY_DIR}/.." ABSOLUTE)

# The two sources of the module are compiled for every line: Play.c checks the PLAY
# peripheral in every function (on a line without it, it only returns the error value),
# Play_Reg.c holds the register access. The HW model of RegMem emulates the write
# protection of the configuration registers and the write-1-to-act registers.
UnitTesting_Add_Test(
    NAME            Play
    TEST_SOURCE     Test_Play.c
    UUT_SOURCES     ${PLAY_DIR}/Play.c
                    ${PLAY_DIR}/Play_Reg.c
    MOCK_HEADERS    ${MCAL_DIR}/Rcc/Rcc_Port.h
                    ${MCAL_DIR}/Nvic/Nvic_Port.h
                    ${MCAL_DIR}/Gpio/Gpio_Port.h
    INCLUDE_DIRS    ${PLAY_DIR}
                    ${MCAL_DIR}/Rcc
                    ${MCAL_DIR}/Nvic
                    ${MCAL_DIR}/Gpio
    LINK_LIBS       ut_RegMem                           # Registers in host memory
                    ut_CmsisHost                        # CMSIS core intrinsics on host
    FORCE_INCLUDES  ${UNIT_TESTING_CMSIS_HOST_HEADER}   # Replaces cmsis_gcc.h
    HOST_LIBS       Ral_Lib                             # ST LL compiled for host
    COVERAGE_EXCLUDE ".*/Ral/.*"
    RUN_SERIAL
)
