/**
 * \author Mr.Nobody
 * \file Test_Play.c
 * \ingroup Play
 * \brief Unit tests of the programmable logic array (PLAY) module.
 *
 * Play.c checks the PLAY peripheral in every function (only the STM32H543 / H553 / H5E4 / H5E5 / H5F4 / H5F5 have
 * it, the other lines only return the error value), every test case is written once and runs on every line: the
 * body of a peripheral test is replaced by `TEST_IGNORE_MESSAGE` on a line without the PLAY, the body of
 * \ref Ut_Play_NoPeripheral_EveryFunctionReturnsError is replaced where the PLAY exists. RCC (clock), NVIC
 * (interrupt line) and GPIO (pins) are mocked by CMock, the PLAY registers are emulated by RegMem.
 *
 * A HW model (UtPlay_HwModel) emulates what plain memory cannot: the configuration registers (filters, elements,
 * outputs) ignore writes while PLAY_CFGCR.UNLOCK = 0, PLAY_FLCLR clears the flags, PLAY_SWINSET / PLAY_SWINCLR
 * change PLAY_SWIN (write-1-to-act registers). The model does not evaluate the logic: the truth tables are proven
 * on the host by \ref Ut_Play_TruthTableConstants_EvaluateToTheDocumentedFunctions and on the target by the
 * integration tests.
 *
 * \par Expected results
 * See the Doxygen block of every test case.
 */

/* ============================= INCLUDES =================================== */
#include "unity.h"                          /* Unity testing framework        */
#include "RegMem.h"                         /* Register memory emulation      */
#include "Play_Port.h"                      /* Module under test              */
#include "Play_Reg.h"                       /* Register access                */
#include "MockRcc_Port.h"                   /* RCC module mock                */
#include "MockNvic_Port.h"                  /* NVIC module mock               */
#include "MockGpio_Port.h"                  /* GPIO module mock               */
#include "Stm32.h"                          /* PLAY registers definition      */
/* ============================= TYPEDEFS =================================== */

/* ======================= FORWARD DECLARATIONS ============================= */

static void UtPlay_FlagCallback( play_FlagId_t flagId );
#if defined(PLAY1)
static void                UtPlay_HwModel                ( void );
static void                UtPlay_HwModelStuckLocked     ( void );
static void                UtPlay_HwModelIgnoreElement0  ( void );
static void                UtPlay_Expect_Init            ( rcc_PeriphId_t rccId );
static void                UtPlay_Init                   ( void );
static void                UtPlay_Init_Started           ( void );
static nvic_RequestState_t UtPlay_NvicSetHandlerStub     ( nvic_PeriphIrqList_t irqId,
                                                            const nvic_IsrCallback_t irqHandler,
                                                            int callCnt );
static gpio_RequestState_t UtPlay_GpioInitStub           ( gpio_Config_t * gpioConfig, int callCnt );
#endif /* PLAY1 */

/* ========================= SYMBOLIC CONSTANTS ============================= */

/** Expected version of the module */
#define UT_PLAY_VERSION_MAJOR               ( 1u )
#define UT_PLAY_VERSION_MINOR               ( 0u )
#define UT_PLAY_VERSION_PATCH               ( 0u )

/** Interrupt priority used by the tests */
#define UT_PLAY_IRQ_PRIO                    ( 5u )

/** Register value without any bit set */
#define UT_PLAY_REG_ZERO                    ( 0x00000000u )

/** Register value with every bit set */
#define UT_PLAY_REG_ALL_ONES                ( 0xFFFFFFFFu )

/** Sentinel written to a register to prove that it was not touched */
#define UT_PLAY_SENTINEL                    ( 0x1234u )

/** Value of PLAY_LExCFG2 of an element (not 15) with every input constant 0 and the register clocked always:
 *  IN0..IN3 = 15 (fields at bits 0, 6, 12, 18), CK_SEL = 1 (field at bit 24) */
#define UT_PLAY_LECFG2_DEFAULT              ( 0x013CF3CFu )

/** Value of PLAY_LExCFG2 of the element 15 with every input constant 0 (code 3) and the register clocked always */
#define UT_PLAY_LECFG2_DEFAULT_ELEMENT_15   ( 0x010C30C3u )

/** Custom element 3: IN0 = array input 0 (32), IN1 = array input 5 (37), IN2 = software input 2 (50),
 *  IN3 = registered output 3 (19), CK_SEL = array input 7 (39) */
#define UT_PLAY_LECFG2_CUSTOM               ( 0x274F2960u )

/** Custom input 4: PREMUXSEL = 5 (bit 16), EDGEDET = 3 (bit 8), WIDTH = 9 (bit 0) */
#define UT_PLAY_FILTCFG_CUSTOM              ( 0x00050309u )

/** Hardware selection code of the registered output 7 as the source of an array output */
#define UT_PLAY_OUT_CODE_REGISTERED_7       ( 23u )

/** Custom flag with the falling edge and the interrupt (flag registered output of the element 5: index 5) */
#define UT_PLAY_CUSTOM_FLAG                 ( 5u )

/** Value of PLAY_FLCTL with every flag set by the rising edge except the custom flag */
#define UT_PLAY_FLCTL_CUSTOM                ( 0xFFFFFFDFu )

/** Value of PLAY_FLIER with the custom flag enabled */
#define UT_PLAY_FLIER_CUSTOM                ( 0x00000020u )

/** Elements seeing the direct output with the code k (k = 0 to 15), bit n = element n (RM Table 199 by code) */
#define UT_PLAY_SEEING_CODES \
    0xEEEFu, 0xCCCEu, 0x888Cu, 0x0008u, 0xEEFEu, 0xCCECu, 0x88C8u, 0x0080u, \
    0xEFEEu, 0xCECCu, 0x0C88u, 0x0800u, 0xFEEEu, 0xECCCu, 0xC888u, 0x8000u

/** Index of the third input of an element */
#define UT_PLAY_INPUT_IDX_2                 ( 2u )

/** Filter width used by the tests */
#define UT_PLAY_FILTER_WIDTH                ( 9u )

/** Reserved codes of the clock enable selection (RM Table 200) */
#define UT_PLAY_CE_RESERVED_LOW             ( 3u )
#define UT_PLAY_CE_RESERVED_MID             ( 7u )
#define UT_PLAY_CE_RESERVED_HIGH            ( 15u )

/** Count of the input combinations of a truth table */
#define UT_PLAY_COMBINATION_CNT             ( 16u )

/** Last flag */
#define UT_PLAY_LAST_FLAG                   ( PLAY_FLAG_ID_CNT - 1u )

/** Value of a function state that is not in the enumeration */
#define UT_PLAY_INVALID_STATE               ( 2u )

/** Count of the codes of the direct outputs of the elements */
#define UT_PLAY_DIRECT_CODE_CNT             ( 16u )

/** Flags of the interrupt handler tests: direct 3, registered 4 (bit 20), direct 7 without its interrupt */
#define UT_PLAY_ISR_FLAG_A                  ( 3u )
#define UT_PLAY_ISR_FLAG_B                  ( 20u )
#define UT_PLAY_ISR_FLAG_DISABLED           ( 7u )

/** Selected source of the output 3 in the output level test: registered output 5 (code 21) */
#define UT_PLAY_OUT3_SOURCE_CODE            ( 21u )

/** Count of the calls of the flag callback expected once */
#define UT_PLAY_CALLS_ONCE                  ( 1u )

/** Count of the calls of the flag callback expected twice */
#define UT_PLAY_CALLS_TWICE                 ( 2u )

/** Count of the elements of the kernel clock source table of the init test */
#define UT_PLAY_CLK_SRC_TEST_CNT            ( 5u )

/** Input pin used by the pin test, exists on every line with the PLAY (STM32CubeMX database) */
#define UT_PLAY_INPUT_PIN                   PLAY_IN12_PIN_PE9

/** Output pin used by the pin test, exists on every line with the PLAY (STM32CubeMX database) */
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
#define UT_PLAY_OUTPUT_PIN                  PLAY_OUT0_PIN_PD11
#define UT_PLAY_OUTPUT_PIN_PORT             ( GPIO_PORT_D )
#define UT_PLAY_OUTPUT_PIN_ID               ( GPIO_PIN_ID_11 )
#else
#define UT_PLAY_OUTPUT_PIN                  PLAY_OUT0_PIN_PC12
#define UT_PLAY_OUTPUT_PIN_PORT             ( GPIO_PORT_C )
#define UT_PLAY_OUTPUT_PIN_ID               ( GPIO_PIN_ID_12 )
#endif

/* ========================== EXPORTED VARIABLES ============================= */

/* =========================== LOCAL VARIABLES ============================== */

/** Count of calls of \ref UtPlay_FlagCallback */
static uint32_t        utPlay_CallbackCnt;

/** Flags passed to \ref UtPlay_FlagCallback in the order of the calls */
static play_FlagId_t   utPlay_CallbackFlag[ PLAY_FLAG_ID_CNT ];

#if defined(PLAY1)

/** Interrupt handler registered by the module */
static nvic_IsrCallback_t utPlay_Isr;

/** Configuration passed to the last Gpio_Init call */
static gpio_Config_t   utPlay_GpioConfig;

/** Shadow of the configuration registers (writes are ignored while the configuration is locked) */
static uint32_t        utPlay_ShadowFilt[ PLAY_INPUT_CNT ];
static uint32_t        utPlay_ShadowLe1[ PLAY_ELEMENT_CNT ];
static uint32_t        utPlay_ShadowLe2[ PLAY_ELEMENT_CNT ];
static uint32_t        utPlay_ShadowOut[ PLAY_OUTPUT_CNT ];

/**
 * Elements that see the direct output of the element with the code k (bit n = element n), copied from the table
 * of the RM0517 (Table 199) organized by the selection code, independent of the table of the module that is
 * organized by the element.
 */
static const uint16_t utPlay_ElementsSeeingCode[ UT_PLAY_DIRECT_CODE_CNT ] =
{
    UT_PLAY_SEEING_CODES
};

#endif /* PLAY1 */

/* ============================ TEST FIXTURE ================================ */

void setUp( void )
{
    TEST_ASSERT_EQUAL( REGMEM_REQUEST_OK, RegMem_Reset() );
#if defined(PLAY1)
    TEST_ASSERT_EQUAL( REGMEM_REQUEST_OK, RegMem_Set_ModelActive( UtPlay_HwModel ) );
    Nvic_Set_PeriphIrq_Handler_Stub( UtPlay_NvicSetHandlerStub );
    Gpio_Init_Stub( UtPlay_GpioInitStub );
    utPlay_Isr = PLAY_NULL_PTR;
#endif /* PLAY1 */

    utPlay_CallbackCnt = 0u;
}


void tearDown( void )
{
    /* Mocks are verified by the generated runner */
}

/* ========================== MODULE VERSION ================================ */

/**
 * \brief   Play_Get_ModuleVersion() returns the version of the module.
 *
 * \par Expected results
 * - Version is 1.0.0 (Major 1, Minor 0, Patch 0), the same on every line (common function).
 */
void Ut_Play_Get_ModuleVersion_ReturnsVersion( void )
{
    const play_ModuleVersion_t version = Play_Get_ModuleVersion();

    TEST_ASSERT_EQUAL_UINT8( UT_PLAY_VERSION_MAJOR, version.Major );
    TEST_ASSERT_EQUAL_UINT8( UT_PLAY_VERSION_MINOR, version.Minor );
    TEST_ASSERT_EQUAL_UINT8( UT_PLAY_VERSION_PATCH, version.Patch );
}

/* ============================ TRUTH TABLES ================================ */

/**
 * \brief   The truth table constants evaluate to the documented functions for every input combination.
 *
 * \details The bit n of a table is the output for the combination n (input 0 = bit 0 of n, input 3 = bit 3 of n).
 *          The test evaluates every table for the 16 combinations and compares it with the boolean expression.
 *
 * \par Expected results
 * - AND2, OR2, XOR2, A_AND_NOT_B ignore the inputs 2 and 3, MUX selects by the input 2, the latch sets by the input 0,
 *   clears by the input 1 and holds by the input 2 (the set has priority).
 */
void Ut_Play_TruthTableConstants_EvaluateToTheDocumentedFunctions( void )
{
    for( uint32_t combination = 0u; UT_PLAY_COMBINATION_CNT > combination; combination++ )
    {
        const uint32_t in0 = ( ( combination >> 0u ) & 1u );
        const uint32_t in1 = ( ( combination >> 1u ) & 1u );
        const uint32_t in2 = ( ( combination >> 2u ) & 1u );

        TEST_ASSERT_EQUAL_UINT32( ( in0 & in1 ), ( ( PLAY_LUT_AND2 >> combination ) & 1u ) );
        TEST_ASSERT_EQUAL_UINT32( ( in0 | in1 ), ( ( PLAY_LUT_OR2 >> combination ) & 1u ) );
        TEST_ASSERT_EQUAL_UINT32( ( in0 ^ in1 ), ( ( PLAY_LUT_XOR2 >> combination ) & 1u ) );
        TEST_ASSERT_EQUAL_UINT32( ( in0 & ( 1u - in1 ) ), ( ( PLAY_LUT_A_AND_NOT_B >> combination ) & 1u ) );

        if( 0u != in2 )
        {
            TEST_ASSERT_EQUAL_UINT32( in1, ( ( PLAY_LUT_MUX >> combination ) & 1u ) );
        }
        else
        {
            TEST_ASSERT_EQUAL_UINT32( in0, ( ( PLAY_LUT_MUX >> combination ) & 1u ) );
        }

        TEST_ASSERT_EQUAL_UINT32( ( in0 | ( in2 & ( 1u - in1 ) ) ),
                                  ( ( PLAY_LUT_SET_RESET_LATCH >> combination ) & 1u ) );
    }
}

/* ================================= INIT =================================== */

/**
 * \brief   Play_Init() enables the clock, unlocks the configuration and configures the interrupt.
 *
 * \par Expected results
 * - Request is OK, the clock (PCLK3 source), the handler, the priority and the interrupt line are requested.
 * - PLAY_CFGCR.UNLOCK is set, the state is inactive and the lock is not active.
 */
void Ut_Play_Init_ValidConfig_EnablesClockAndConfiguresIrq( void )
{
#if defined(PLAY1)
    play_State_t         playState = PLAY_STATE_UNINIT;
    play_FunctionState_t lockState = PLAY_FUNCTION_ACTIVE;

    UtPlay_Init();

    TEST_ASSERT_BITS_HIGH( PLAY_CFGCR_UNLOCK, PLAY1->CFGCR );
    TEST_ASSERT_NOT_NULL( utPlay_Isr );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_State( &playState ) );
    TEST_ASSERT_EQUAL( PLAY_STATE_INACTIVE, playState );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_LockState( &lockState ) );
    TEST_ASSERT_EQUAL( PLAY_FUNCTION_INACTIVE, lockState );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Init() with every kernel clock source requests the Rcc identifier of the source.
 *
 * \details Initializes and deinitializes the module with PCLK3, PLL2P, LSE, LSI and CLKP.
 *
 * \par Expected results
 * - Every source requests its own Rcc identifier (RCC_PERIPH_PLAY1_*), Play_Deinit releases the same identifier.
 */
void Ut_Play_Init_EveryClockSource_RequestsItsRccId( void )
{
#if defined(PLAY1)
    static const play_ClkSource_t clkSource[ UT_PLAY_CLK_SRC_TEST_CNT ] =
    {
        PLAY_CLK_SRC_PCLK3, PLAY_CLK_SRC_PLL2P, PLAY_CLK_SRC_LSE, PLAY_CLK_SRC_LSI, PLAY_CLK_SRC_CLKP
    };
    static const rcc_PeriphId_t rccId[ UT_PLAY_CLK_SRC_TEST_CNT ] =
    {
        RCC_PERIPH_PLAY1_PCLK3, RCC_PERIPH_PLAY1_PLL2P, RCC_PERIPH_PLAY1_LSE,
        RCC_PERIPH_PLAY1_LSI,   RCC_PERIPH_PLAY1_CLKP
    };

    for( uint32_t idx = 0u; UT_PLAY_CLK_SRC_TEST_CNT > idx; idx++ )
    {
        play_Config_t config;

        TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
        config.ClkSource   = clkSource[ idx ];
        config.IrqPriority = UT_PLAY_IRQ_PRIO;

        UtPlay_Expect_Init( rccId[ idx ] );
        TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Init( &config ) );

        Nvic_Set_PeriphIrq_Inactive_ExpectAndReturn( NVIC_PERIPH_IRQ_PLAY1, NVIC_REQUEST_OK );
        Rcc_Set_PeriphInactive_ExpectAndReturn( rccId[ idx ], RCC_REQUEST_OK );
        TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Deinit() );
    }
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Init() with the PLL3R source follows the presence of the PLL3 on the line.
 *
 * \par Expected results
 * - Where the line has the PLL3 (RCC_CR_PLL3ON) the clock RCC_PERIPH_PLAY1_PLL3R is requested and the request is OK.
 * - Otherwise the request is an error and the Rcc module is not called.
 */
void Ut_Play_Init_Pll3rSource_FollowsPll3Presence( void )
{
#if defined(PLAY1)
    play_Config_t config;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.ClkSource   = PLAY_CLK_SRC_PLL3R;
    config.IrqPriority = UT_PLAY_IRQ_PRIO;

#if defined(RCC_CR_PLL3ON)
    UtPlay_Expect_Init( RCC_PERIPH_PLAY1_PLL3R );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Init( &config ) );
#else
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Init( &config ) );
#endif /* RCC_CR_PLL3ON */
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Init() rejects a PLAY_NULL_PTR configuration and an invalid clock source before it touches anything.
 *
 * \par Expected results
 * - PLAY_NULL_PTR pointer, PLAY_CLK_SRC_UNUSED and PLAY_CLK_SRC_CNT return an error, no mocked function is called.
 */
void Ut_Play_Init_InvalidConfig_ReturnsError( void )
{
#if defined(PLAY1)
    play_Config_t config;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Init( PLAY_NULL_PTR ) );

    config.ClkSource = PLAY_CLK_SRC_UNUSED;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Init( &config ) );

    config.ClkSource = PLAY_CLK_SRC_CNT;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Init( &config ) );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Init() returns an error when the clock cannot be enabled.
 *
 * \par Expected results
 * - Error is returned, neither the interrupt nor the register is touched (only the clock was requested).
 */
void Ut_Play_Init_ClockFails_ReturnsError( void )
{
#if defined(PLAY1)
    play_Config_t config;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );

    Rcc_Set_PeriphActive_ExpectAndReturn( RCC_PERIPH_PLAY1_PCLK3, RCC_REQUEST_ERROR );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Init( &config ) );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_REG_ZERO, PLAY1->CFGCR );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Init() releases the clock and the interrupt when the interrupt priority is rejected.
 *
 * \par Expected results
 * - Error is returned, the interrupt line and the clock are released, the module stays not initialized.
 */
void Ut_Play_Init_IrqFails_ReleasesClock( void )
{
#if defined(PLAY1)
    play_Config_t config;
    play_State_t  playState = PLAY_STATE_ACTIVE;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );

    Rcc_Set_PeriphActive_ExpectAndReturn( RCC_PERIPH_PLAY1_PCLK3, RCC_REQUEST_OK );
    Nvic_Set_PeriphIrq_Prio_ExpectAndReturn( NVIC_PERIPH_IRQ_PLAY1, config.IrqPriority, NVIC_REQUEST_ERROR );
    Nvic_Set_PeriphIrq_Inactive_ExpectAndReturn( NVIC_PERIPH_IRQ_PLAY1, NVIC_REQUEST_OK );
    Rcc_Set_PeriphInactive_ExpectAndReturn( RCC_PERIPH_PLAY1_PCLK3, RCC_REQUEST_OK );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Init( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_State( &playState ) );
    TEST_ASSERT_EQUAL( PLAY_STATE_UNINIT, playState );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Init() releases the clock when the unlock bit does not take the value.
 *
 * \details The HW model keeps PLAY_CFGCR.UNLOCK clear.
 *
 * \par Expected results
 * - Error is returned (read-back of the bit differs), the clock is released, the interrupt is not configured.
 */
void Ut_Play_Init_UnlockNotTaken_ReleasesClock( void )
{
#if defined(PLAY1)
    play_Config_t config;

    TEST_ASSERT_EQUAL( REGMEM_REQUEST_OK, RegMem_Set_ModelInactive() );
    TEST_ASSERT_EQUAL( REGMEM_REQUEST_OK, RegMem_Set_ModelActive( UtPlay_HwModelStuckLocked ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );

    Rcc_Set_PeriphActive_ExpectAndReturn( RCC_PERIPH_PLAY1_PCLK3, RCC_REQUEST_OK );
    Nvic_Set_PeriphIrq_Inactive_ExpectAndReturn( NVIC_PERIPH_IRQ_PLAY1, NVIC_REQUEST_OK );
    Rcc_Set_PeriphInactive_ExpectAndReturn( RCC_PERIPH_PLAY1_PCLK3, RCC_REQUEST_OK );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Init( &config ) );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   A second Play_Init() returns an error and does not touch the hardware.
 *
 * \par Expected results
 * - Second call returns an error without any mocked call (the first call was set up with expectations only once).
 */
void Ut_Play_Init_Twice_ReturnsError( void )
{
#if defined(PLAY1)
    play_Config_t config;

    UtPlay_Init();
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Init( &config ) );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}

/* =============================== DEINIT =================================== */

/**
 * \brief   Play_Deinit() disables the flag interrupts, the interrupt line, the clock and unlocks the registers.
 *
 * \par Expected results
 * - Request is OK, PLAY_FLIER is cleared, the module is not initialized (a getter returns an error).
 */
void Ut_Play_Deinit_Initialized_ReleasesEverything( void )
{
#if defined(PLAY1)
    play_FunctionState_t lockState = PLAY_FUNCTION_INACTIVE;

    UtPlay_Init();
    PLAY1->FLIER = UT_PLAY_FLIER_CUSTOM;

    Nvic_Set_PeriphIrq_Inactive_ExpectAndReturn( NVIC_PERIPH_IRQ_PLAY1, NVIC_REQUEST_OK );
    Rcc_Set_PeriphInactive_ExpectAndReturn( RCC_PERIPH_PLAY1_PCLK3, RCC_REQUEST_OK );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Deinit() );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_REG_ZERO, PLAY1->FLIER );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_LockState( &lockState ) );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Deinit() of a not initialized module and of a locked module returns an error.
 *
 * \par Expected results
 * - Not initialized: error without any mocked call.
 * - Locked (running array): error without any mocked call, the module stays initialized.
 */
void Ut_Play_Deinit_NotInitializedOrLocked_ReturnsError( void )
{
#if defined(PLAY1)
    play_FunctionState_t lockState = PLAY_FUNCTION_INACTIVE;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Deinit() );

    UtPlay_Init_Started();
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Lock() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Deinit() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_LockState( &lockState ) );
    TEST_ASSERT_EQUAL( PLAY_FUNCTION_ACTIVE, lockState );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}

/* ============================= DEFAULT CONFIG ============================= */

/**
 * \brief   Play_Get_DefaultConfig() fills a valid configuration and rejects a PLAY_NULL_PTR pointer.
 *
 * \par Expected results
 * - Clock PCLK3, priority proposed, no callback, every element has the table 0, four constant 0 inputs and the
 *   clock enable always, every input from the pin without filter, the output n from the direct output of the
 *   element n, every flag by the rising edge without the interrupt.
 * - PLAY_NULL_PTR pointer returns an error.
 */
void Ut_Play_Get_DefaultConfig_FillsDefaults( void )
{
#if defined(PLAY1)
    play_Config_t config;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_DefaultConfig( PLAY_NULL_PTR ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );

    TEST_ASSERT_EQUAL( PLAY_CLK_SRC_PCLK3, config.ClkSource );
    TEST_ASSERT_NULL( config.FlagCallback );

    for( uint32_t idx = 0u; PLAY_ELEMENT_CNT > idx; idx++ )
    {
        TEST_ASSERT_EQUAL_UINT16( 0u, config.Element[ idx ].Lut );
        TEST_ASSERT_EQUAL( PLAY_CE_ALWAYS, config.Element[ idx ].ClockEnable );
        TEST_ASSERT_EQUAL( PLAY_SRC_ZERO, config.Element[ idx ].Input[ 0u ] );
        TEST_ASSERT_EQUAL( PLAY_SRC_ZERO, config.Element[ idx ].Input[ PLAY_ELEMENT_INPUT_CNT - 1u ] );
        TEST_ASSERT_EQUAL( PLAY_PREMUX_PIN, config.Input[ idx ].Premux );
        TEST_ASSERT_EQUAL_UINT8( 0u, config.Input[ idx ].FilterWidth );
        TEST_ASSERT_EQUAL( PLAY_EDGE_DETECT_NONE, config.Input[ idx ].EdgeDetect );
        TEST_ASSERT_EQUAL( idx, config.Output[ idx ] );
    }

    for( uint32_t idx = 0u; PLAY_FLAG_ID_CNT > idx; idx++ )
    {
        TEST_ASSERT_EQUAL( PLAY_FLAG_EDGE_RISING, config.Flag[ idx ].Edge );
        TEST_ASSERT_EQUAL( PLAY_FUNCTION_INACTIVE, config.Flag[ idx ].IrqEnable );
    }
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}

/* ============================== SET CONFIG ================================ */

/**
 * \brief   Play_Set_Config() with the default configuration writes every register and starts the array.
 *
 * \par Expected results
 * - Request is OK, PLAY_CFGCR.UNLOCK is clear (array runs, state active).
 * - Elements: table 0, constant 0 inputs (code 15, the element 15 code 3), clock enable always; inputs without
 *   filter; the output n from the direct output n; PLAY_FLCTL is all rising edges, PLAY_FLIER is 0.
 */
void Ut_Play_Set_Config_Default_WritesRegistersAndStarts( void )
{
#if defined(PLAY1)
    play_Config_t config;
    play_State_t  playState = PLAY_STATE_INACTIVE;

    UtPlay_Init();
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Config( &config ) );

    TEST_ASSERT_BITS_LOW( PLAY_CFGCR_UNLOCK, PLAY1->CFGCR );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_State( &playState ) );
    TEST_ASSERT_EQUAL( PLAY_STATE_ACTIVE, playState );

    for( uint32_t idx = 0u; PLAY_ELEMENT_CNT > idx; idx++ )
    {
        TEST_ASSERT_EQUAL_HEX32( UT_PLAY_REG_ZERO, PLAY1->LECFG1[ idx ] );
        TEST_ASSERT_EQUAL_HEX32( UT_PLAY_REG_ZERO, PLAY1->FILTCFG[ idx ] );
        TEST_ASSERT_EQUAL_HEX32( idx, PLAY1->OUTCFG[ idx ] );

        if( ( PLAY_ELEMENT_CNT - 1u ) == idx )
        {
            TEST_ASSERT_EQUAL_HEX32( UT_PLAY_LECFG2_DEFAULT_ELEMENT_15, PLAY1->LECFG2[ idx ] );
        }
        else
        {
            TEST_ASSERT_EQUAL_HEX32( UT_PLAY_LECFG2_DEFAULT, PLAY1->LECFG2[ idx ] );
        }
    }

    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_REG_ALL_ONES, PLAY1->FLCTL );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_REG_ZERO, PLAY1->FLIER );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Set_Config() of a running array stops it, rewrites the registers and starts it again.
 *
 * \details The configuration registers ignore writes while the array runs (the HW model), so the second call
 *          succeeds only when the array is unlocked before the writes.
 *
 * \par Expected results
 * - The second configuration (custom element 3, input 4, output 2, flag 5) is in the registers, the array runs.
 * - PLAY_FLCTL and PLAY_FLIER hold the edge and the interrupt of the flag 5.
 */
void Ut_Play_Set_Config_Running_RewritesInSafeOrderAndFieldsAreEncoded( void )
{
#if defined(PLAY1)
    play_Config_t config;

    UtPlay_Init_Started();
    TEST_ASSERT_BITS_LOW( PLAY_CFGCR_UNLOCK, PLAY1->CFGCR );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.Element[ PLAY_ELEMENT_3 ].Lut         = PLAY_LUT_AND2;
    config.Element[ PLAY_ELEMENT_3 ].Input[ 0u ] = PLAY_SRC_INPUT_0;
    config.Element[ PLAY_ELEMENT_3 ].Input[ 1u ] = PLAY_SRC_INPUT_5;
    config.Element[ PLAY_ELEMENT_3 ].Input[ UT_PLAY_INPUT_IDX_2 ] = PLAY_SRC_SOFTWARE_2;
    config.Element[ PLAY_ELEMENT_3 ].Input[ PLAY_ELEMENT_INPUT_CNT - 1u ] = PLAY_SRC_REGISTERED_3;
    config.Element[ PLAY_ELEMENT_3 ].ClockEnable = PLAY_CE_INPUT_7;
    config.Input[ PLAY_INPUT_4 ].Premux          = PLAY_PREMUX_IN4_LOCKUP;
    config.Input[ PLAY_INPUT_4 ].FilterWidth     = UT_PLAY_FILTER_WIDTH;
    config.Input[ PLAY_INPUT_4 ].EdgeDetect      = PLAY_EDGE_DETECT_BOTH;
    config.Output[ PLAY_OUTPUT_2 ]               = PLAY_OUT_SRC_REGISTERED_7;
    config.Flag[ UT_PLAY_CUSTOM_FLAG ].Edge      = PLAY_FLAG_EDGE_FALLING;
    config.Flag[ UT_PLAY_CUSTOM_FLAG ].IrqEnable = PLAY_FUNCTION_ACTIVE;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Config( &config ) );

    TEST_ASSERT_BITS_LOW( PLAY_CFGCR_UNLOCK, PLAY1->CFGCR );
    TEST_ASSERT_EQUAL_HEX32( PLAY_LUT_AND2, PLAY1->LECFG1[ PLAY_ELEMENT_3 ] );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_LECFG2_CUSTOM, PLAY1->LECFG2[ PLAY_ELEMENT_3 ] );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_FILTCFG_CUSTOM, PLAY1->FILTCFG[ PLAY_INPUT_4 ] );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_OUT_CODE_REGISTERED_7, PLAY1->OUTCFG[ PLAY_OUTPUT_2 ] );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_FLCTL_CUSTOM, PLAY1->FLCTL );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_FLIER_CUSTOM, PLAY1->FLIER );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Set_Config() clears the stale flags before it enables their interrupts.
 *
 * \par Expected results
 * - A flag that was set before the call is clear after it.
 */
void Ut_Play_Set_Config_StaleFlags_AreCleared( void )
{
#if defined(PLAY1)
    play_Config_t config;

    UtPlay_Init();
    PLAY1->FLSTAT = ( 1u << UT_PLAY_ISR_FLAG_A );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Config( &config ) );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_REG_ZERO, PLAY1->FLSTAT );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Set_Config() rejects a reference the hardware does not have before the first register is written.
 *
 * \details The element 4 does not see the direct output of the element 0; the last element of the table is valid.
 *
 * \par Expected results
 * - Error is returned, the array stays stopped, the registers keep their sentinel value.
 */
void Ut_Play_Set_Config_InvisibleDirectOutput_RejectedBeforeAnyWrite( void )
{
#if defined(PLAY1)
    play_Config_t config;

    UtPlay_Init();
    PLAY1->LECFG1[ PLAY_ELEMENT_0 ] = UT_PLAY_SENTINEL;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.Element[ PLAY_ELEMENT_4 ].Input[ UT_PLAY_INPUT_IDX_2 ] = PLAY_SRC_DIRECT_0;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_SENTINEL, PLAY1->LECFG1[ PLAY_ELEMENT_0 ] );
    TEST_ASSERT_BITS_HIGH( PLAY_CFGCR_UNLOCK, PLAY1->CFGCR );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Set_Config() rejects every invalid field before the first register is written.
 *
 * \par Expected results
 * - Every case returns an error and leaves the sentinel of the first element register untouched: the clock enable
 *   of the element itself (registered output), a reserved clock enable code (3 and 15), a source out of the list,
 *   a pre-multiplexer, an edge detection, an output source, a flag edge and a flag interrupt state out of range, and
 *   a pre-multiplexer signal of another array input.
 */
void Ut_Play_Set_Config_InvalidFields_RejectedBeforeAnyWrite( void )
{
#if defined(PLAY1)
    play_Config_t config;

    UtPlay_Init();
    PLAY1->LECFG1[ PLAY_ELEMENT_0 ] = UT_PLAY_SENTINEL;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( PLAY_NULL_PTR ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.Element[ PLAY_ELEMENT_5 ].ClockEnable = PLAY_CE_REGISTERED_5;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.Element[ PLAY_ELEMENT_5 ].ClockEnable = (play_ClockEnable_t)UT_PLAY_CE_RESERVED_LOW;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );

    config.Element[ PLAY_ELEMENT_5 ].ClockEnable = (play_ClockEnable_t)UT_PLAY_CE_RESERVED_HIGH;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.Element[ PLAY_ELEMENT_6 ].Input[ 1u ] = PLAY_SRC_CNT;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.Input[ PLAY_INPUT_9 ].Premux = PLAY_PREMUX_CNT;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.Input[ PLAY_INPUT_9 ].Premux = PLAY_PREMUX_IN8_LOCKUP;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.Input[ PLAY_INPUT_9 ].EdgeDetect = PLAY_EDGE_DETECT_CNT;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.Output[ PLAY_OUTPUT_15 ] = PLAY_OUT_SRC_CNT;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.Flag[ 0u ].Edge = PLAY_FLAG_EDGE_CNT;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.Flag[ UT_PLAY_LAST_FLAG ].IrqEnable = (play_FunctionState_t)UT_PLAY_INVALID_STATE;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );

    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_SENTINEL, PLAY1->LECFG1[ PLAY_ELEMENT_0 ] );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Set_Config() of a not initialized and of a locked module returns an error.
 *
 * \par Expected results
 * - Not initialized: error and no register is written.
 * - Locked: error and the registers keep their value.
 */
void Ut_Play_Set_Config_NotInitializedOrLocked_ReturnsError( void )
{
#if defined(PLAY1)
    play_Config_t config;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_REG_ZERO, PLAY1->CFGCR );

    UtPlay_Init_Started();
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Lock() );
    config.Element[ PLAY_ELEMENT_1 ].Lut = PLAY_LUT_OR2;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_REG_ZERO, PLAY1->LECFG1[ PLAY_ELEMENT_1 ] );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Set_Config() returns an error and leaves the array stopped when an element register does not
 *          hold the written value.
 *
 * \details The HW model forces PLAY_LECFG2 of the element 0 to 0 after every write.
 *
 * \par Expected results
 * - Error is returned, PLAY_CFGCR.UNLOCK stays set (the array is stopped), the state is inactive.
 */
void Ut_Play_Set_Config_ElementRegisterIgnored_ReturnsErrorAndStaysStopped( void )
{
#if defined(PLAY1)
    play_Config_t config;
    play_State_t  playState = PLAY_STATE_ACTIVE;

    UtPlay_Init();
    TEST_ASSERT_EQUAL( REGMEM_REQUEST_OK, RegMem_Set_ModelInactive() );
    TEST_ASSERT_EQUAL( REGMEM_REQUEST_OK, RegMem_Set_ModelActive( UtPlay_HwModelIgnoreElement0 ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );

    TEST_ASSERT_BITS_HIGH( PLAY_CFGCR_UNLOCK, PLAY1->CFGCR );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_State( &playState ) );
    TEST_ASSERT_EQUAL( PLAY_STATE_INACTIVE, playState );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Set_Config() returns an error when the flag control write does not complete (play clock stopped).
 *
 * \details PLAY_MSR.FLCTLWBFS stays set, the bounded wait ends with the error.
 *
 * \par Expected results
 * - Error is returned, the array stays stopped, PLAY_FLCTL is not written.
 */
void Ut_Play_Set_Config_FlagCtlBusy_ReturnsErrorAndStaysStopped( void )
{
#if defined(PLAY1)
    play_Config_t config;

    UtPlay_Init();
    PLAY1->MSR = PLAY_MSR_FLCTLWBFS;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );

    TEST_ASSERT_BITS_HIGH( PLAY_CFGCR_UNLOCK, PLAY1->CFGCR );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_REG_ZERO, PLAY1->FLCTL );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}

/* ============================ ELEMENT ACCESS ============================== */

/**
 * \brief   Play_Set_Element() accepts the direct output of an element exactly where the RM Table 199 allows it.
 *
 * \details For every element and every code of a direct output the test sets the code as the input 0 of the element
 *          and compares the result with the table of the RM organized by the code (utPlay_ElementsSeeingCode).
 *
 * \par Expected results
 * - 256 combinations: accepted when the element sees the output (and the code is in the register), rejected otherwise.
 * - The registers of a rejected element keep their sentinel value.
 */
void Ut_Play_Set_Element_DirectOutputs_AcceptedOnlyWhereVisible( void )
{
#if defined(PLAY1)
    UtPlay_Init();

    for( uint32_t elementIdx = 0u; PLAY_ELEMENT_CNT > elementIdx; elementIdx++ )
    {
        for( uint32_t code = 0u; UT_PLAY_DIRECT_CODE_CNT > code; code++ )
        {
            play_Element_t element =
            {
                .Lut         = PLAY_LUT_OR2,
                .Input       = { (play_Source_t)code, PLAY_SRC_ZERO, PLAY_SRC_ZERO, PLAY_SRC_ZERO },
                .ClockEnable = PLAY_CE_DISABLED
            };
            const uint32_t visible = ( ( (uint32_t)utPlay_ElementsSeeingCode[ code ] >> elementIdx ) & 1u );

            PLAY1->LECFG1[ elementIdx ] = UT_PLAY_SENTINEL;

            if( 0u != visible )
            {
                TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Element( (play_ElementId_t)elementIdx, &element ) );
                TEST_ASSERT_EQUAL_HEX32( code, ( PLAY1->LECFG2[ elementIdx ] & PLAY_LExCFG2_IN0_SEL_Msk ) );
            }
            else
            {
                TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Element( (play_ElementId_t)elementIdx, &element ) );
                TEST_ASSERT_EQUAL_HEX32( UT_PLAY_SENTINEL, PLAY1->LECFG1[ elementIdx ] );
            }
        }
    }
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Set_Element() and Play_Get_Element() round trip with every kind of source.
 *
 * \par Expected results
 * - The custom element 3 is written (LUT, selection codes and clock enable) and read back unchanged.
 * - The constant 0 source is read back as PLAY_SRC_ZERO.
 */
void Ut_Play_Get_Element_AfterSet_ReturnsTheSameElement( void )
{
#if defined(PLAY1)
    play_Element_t element =
    {
        .Lut         = PLAY_LUT_MUX,
        .Input       = { PLAY_SRC_INPUT_0, PLAY_SRC_INPUT_5, PLAY_SRC_SOFTWARE_2, PLAY_SRC_REGISTERED_3 },
        .ClockEnable = PLAY_CE_INPUT_7
    };
    play_Element_t readBack = { 0 };

    UtPlay_Init();

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Element( PLAY_ELEMENT_3, &element ) );
    TEST_ASSERT_EQUAL_HEX32( PLAY_LUT_MUX, PLAY1->LECFG1[ PLAY_ELEMENT_3 ] );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_LECFG2_CUSTOM, PLAY1->LECFG2[ PLAY_ELEMENT_3 ] );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_Element( PLAY_ELEMENT_3, &readBack ) );
    TEST_ASSERT_EQUAL_UINT16( PLAY_LUT_MUX, readBack.Lut );
    TEST_ASSERT_EQUAL( PLAY_SRC_INPUT_0, readBack.Input[ 0u ] );
    TEST_ASSERT_EQUAL( PLAY_SRC_INPUT_5, readBack.Input[ 1u ] );
    TEST_ASSERT_EQUAL( PLAY_SRC_SOFTWARE_2, readBack.Input[ UT_PLAY_INPUT_IDX_2 ] );
    TEST_ASSERT_EQUAL( PLAY_SRC_REGISTERED_3, readBack.Input[ PLAY_ELEMENT_INPUT_CNT - 1u ] );
    TEST_ASSERT_EQUAL( PLAY_CE_INPUT_7, readBack.ClockEnable );

    element.Input[ 0u ] = PLAY_SRC_ZERO;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Element( PLAY_ELEMENT_3, &element ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_Element( PLAY_ELEMENT_3, &readBack ) );
    TEST_ASSERT_EQUAL( PLAY_SRC_ZERO, readBack.Input[ 0u ] );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Get_Element() reads the hardware codes that read logic 0 as PLAY_SRC_ZERO and reserved clock codes
 *          as PLAY_CE_DISABLED.
 *
 * \par Expected results
 * - The input code 0 of the element 4 (direct output of the element 0, invisible there) is PLAY_SRC_ZERO, the code 0
 *   of the element 1 is PLAY_SRC_DIRECT_0; the clock enable code 7 (reserved) is PLAY_CE_DISABLED.
 */
void Ut_Play_Get_Element_ReservedCodes_AreReportedAsZeroAndDisabled( void )
{
#if defined(PLAY1)
    play_Element_t element = { 0 };

    UtPlay_Init();
    PLAY1->LECFG2[ PLAY_ELEMENT_4 ] = ( UT_PLAY_CE_RESERVED_MID << PLAY_LExCFG2_CK_SEL_Pos );
    PLAY1->LECFG2[ PLAY_ELEMENT_1 ] = 0u;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_Element( PLAY_ELEMENT_4, &element ) );
    TEST_ASSERT_EQUAL( PLAY_SRC_ZERO, element.Input[ 0u ] );
    TEST_ASSERT_EQUAL( PLAY_CE_DISABLED, element.ClockEnable );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_Element( PLAY_ELEMENT_1, &element ) );
    TEST_ASSERT_EQUAL( PLAY_SRC_DIRECT_0, element.Input[ 0u ] );
    TEST_ASSERT_EQUAL( PLAY_CE_DISABLED, element.ClockEnable );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Set_Element() and Play_Get_Element() reject invalid parameters and wrong states.
 *
 * \par Expected results
 * - Not initialized, invalid element, PLAY_NULL_PTR pointer, running array and locked module: error, no register
 *   written.
 */
void Ut_Play_Set_Element_InvalidOrWrongState_ReturnsError( void )
{
#if defined(PLAY1)
    play_Element_t element =
    {
        .Lut         = PLAY_LUT_AND2,
        .Input       = { PLAY_SRC_ZERO, PLAY_SRC_ZERO, PLAY_SRC_ZERO, PLAY_SRC_ZERO },
        .ClockEnable = PLAY_CE_ALWAYS
    };

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Element( PLAY_ELEMENT_0, &element ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_Element( PLAY_ELEMENT_0, &element ) );

    UtPlay_Init();
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Element( PLAY_ELEMENT_CNT, &element ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Element( PLAY_ELEMENT_0, PLAY_NULL_PTR ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_Element( PLAY_ELEMENT_CNT, &element ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_Element( PLAY_ELEMENT_0, PLAY_NULL_PTR ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Active() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Element( PLAY_ELEMENT_0, &element ) );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_REG_ZERO, PLAY1->LECFG1[ PLAY_ELEMENT_0 ] );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Lock() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Element( PLAY_ELEMENT_0, &element ) );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Set_InputConditioning() writes the filter register of an input.
 *
 * \par Expected results
 * - Custom input 4 (pre-multiplexer LOCKUP = code 5, filter 9, both edges) is in PLAY_FILTCFG[4].
 * - Out of range values, a pre-multiplexer signal of another input, a running array, a locked module and a not
 *   initialized module return an error.
 */
void Ut_Play_Set_InputConditioning_StoppedArray_WritesFilterRegister( void )
{
#if defined(PLAY1)
    play_Input_t input =
    {
        .Premux      = PLAY_PREMUX_IN4_LOCKUP,
        .FilterWidth = UT_PLAY_FILTER_WIDTH,
        .EdgeDetect  = PLAY_EDGE_DETECT_BOTH
    };

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_InputConditioning( PLAY_INPUT_4, &input ) );

    UtPlay_Init();
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_InputConditioning( PLAY_INPUT_4, &input ) );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_FILTCFG_CUSTOM, PLAY1->FILTCFG[ PLAY_INPUT_4 ] );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_InputConditioning( PLAY_INPUT_CNT, &input ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_InputConditioning( PLAY_INPUT_4, PLAY_NULL_PTR ) );

    input.Premux = PLAY_PREMUX_CNT;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_InputConditioning( PLAY_INPUT_4, &input ) );

    input.Premux = PLAY_PREMUX_IN3_NMI;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_InputConditioning( PLAY_INPUT_4, &input ) );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_FILTCFG_CUSTOM, PLAY1->FILTCFG[ PLAY_INPUT_4 ] );

    input.Premux     = PLAY_PREMUX_PIN;
    input.EdgeDetect = PLAY_EDGE_DETECT_CNT;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_InputConditioning( PLAY_INPUT_4, &input ) );

    input.EdgeDetect = PLAY_EDGE_DETECT_NONE;
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Active() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_InputConditioning( PLAY_INPUT_4, &input ) );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_FILTCFG_CUSTOM, PLAY1->FILTCFG[ PLAY_INPUT_4 ] );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}

/* ================================ CONTROL ================================= */

/**
 * \brief   Play_Set_Active() and Play_Set_Inactive() start and stop the array.
 *
 * \par Expected results
 * - Active: PLAY_CFGCR.UNLOCK is clear, the state is active; repeated call is OK.
 * - Inactive: PLAY_CFGCR.UNLOCK is set, the state is inactive; repeated call is OK.
 * - Not initialized module returns an error for both.
 */
void Ut_Play_SetActiveInactive_TogglesTheArray( void )
{
#if defined(PLAY1)
    play_State_t playState = PLAY_STATE_UNINIT;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Active() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Inactive() );

    UtPlay_Init();

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Active() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Active() );
    TEST_ASSERT_BITS_LOW( PLAY_CFGCR_UNLOCK, PLAY1->CFGCR );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_State( &playState ) );
    TEST_ASSERT_EQUAL( PLAY_STATE_ACTIVE, playState );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Inactive() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Inactive() );
    TEST_ASSERT_BITS_HIGH( PLAY_CFGCR_UNLOCK, PLAY1->CFGCR );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_State( &playState ) );
    TEST_ASSERT_EQUAL( PLAY_STATE_INACTIVE, playState );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_State( PLAY_NULL_PTR ) );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Set_Lock() freezes the configuration of a running array until the reset.
 *
 * \par Expected results
 * - Stopped array: Play_Set_Lock returns an error (nothing to freeze), the lock stays inactive.
 * - Running array: lock is OK and active; Play_Set_Inactive, Play_Set_Config and Play_Deinit return an error,
 *   the array keeps running, the software inputs still work.
 * - Play_Get_LockState rejects a PLAY_NULL_PTR pointer.
 */
void Ut_Play_Set_Lock_RunningArray_FreezesTheConfiguration( void )
{
#if defined(PLAY1)
    play_FunctionState_t lockState = PLAY_FUNCTION_INACTIVE;
    play_Config_t        config;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Lock() );

    UtPlay_Init();
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Lock() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_LockState( &lockState ) );
    TEST_ASSERT_EQUAL( PLAY_FUNCTION_INACTIVE, lockState );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Active() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Lock() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_LockState( &lockState ) );
    TEST_ASSERT_EQUAL( PLAY_FUNCTION_ACTIVE, lockState );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_LockState( PLAY_NULL_PTR ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Inactive() );
    TEST_ASSERT_BITS_LOW( PLAY_CFGCR_UNLOCK, PLAY1->CFGCR );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Deinit() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_SoftwareInput( PLAY_SOFTWARE_INPUT_0, PLAY_LEVEL_HIGH ) );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}

/* ============================= SOFTWARE INTERFACE ========================= */

/**
 * \brief   Play_Set_SoftwareInput() sets and clears a software input with the set / clear registers.
 *
 * \par Expected results
 * - High level sets the bit of PLAY_SWIN, low level clears it, other bits are not changed.
 * - Invalid input, invalid level and not initialized module return an error.
 */
void Ut_Play_Set_SoftwareInput_HighAndLow_SetsAndClearsTheBit( void )
{
#if defined(PLAY1)
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_SoftwareInput( PLAY_SOFTWARE_INPUT_2, PLAY_LEVEL_HIGH ) );

    UtPlay_Init_Started();

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_SoftwareInput( PLAY_SOFTWARE_INPUT_2, PLAY_LEVEL_HIGH ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_SoftwareInput( PLAY_SOFTWARE_INPUT_15, PLAY_LEVEL_HIGH ) );
    TEST_ASSERT_EQUAL_HEX32( ( PLAY_SWIN_SWIN2 | PLAY_SWIN_SWIN15 ), PLAY1->SWIN );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_SoftwareInput( PLAY_SOFTWARE_INPUT_2, PLAY_LEVEL_LOW ) );
    TEST_ASSERT_EQUAL_HEX32( PLAY_SWIN_SWIN15, PLAY1->SWIN );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_SoftwareInput( PLAY_SOFTWARE_INPUT_CNT, PLAY_LEVEL_HIGH ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR,
                       Play_Set_SoftwareInput( PLAY_SOFTWARE_INPUT_0, (play_Level_t)UT_PLAY_INVALID_STATE ) );
    TEST_ASSERT_EQUAL_HEX32( PLAY_SWIN_SWIN15, PLAY1->SWIN );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Set_SoftwareInput() returns an error and writes nothing while the previous write is pending.
 *
 * \details PLAY_MSR.SWINWBFS stays set (play clock stopped), the bounded wait ends with the error.
 *
 * \par Expected results
 * - Error is returned and PLAY_SWIN stays 0.
 */
void Ut_Play_Set_SoftwareInput_WritePending_ReturnsError( void )
{
#if defined(PLAY1)
    UtPlay_Init_Started();
    PLAY1->MSR = PLAY_MSR_SWINWBFS;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_SoftwareInput( PLAY_SOFTWARE_INPUT_1, PLAY_LEVEL_HIGH ) );
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_REG_ZERO, PLAY1->SWIN );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Get_Output() reads the level of the logic element output the array output is connected to.
 *
 * \par Expected results
 * - Output 3 is connected to the registered output of the element 5 (code 21): the level follows PLAY_OSR bit 21.
 * - Invalid output, PLAY_NULL_PTR pointer and not initialized module return an error.
 */
void Ut_Play_Get_Output_ReadsTheStatusBitOfTheSelectedSource( void )
{
#if defined(PLAY1)
    play_Level_t level = PLAY_LEVEL_LOW;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_Output( PLAY_OUTPUT_3, &level ) );

    UtPlay_Init();
    PLAY1->OUTCFG[ PLAY_OUTPUT_3 ] = UT_PLAY_OUT3_SOURCE_CODE;

    PLAY1->OSR = ( 1u << UT_PLAY_OUT3_SOURCE_CODE );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_Output( PLAY_OUTPUT_3, &level ) );
    TEST_ASSERT_EQUAL( PLAY_LEVEL_HIGH, level );

    PLAY1->OSR = ~( 1u << UT_PLAY_OUT3_SOURCE_CODE );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_Output( PLAY_OUTPUT_3, &level ) );
    TEST_ASSERT_EQUAL( PLAY_LEVEL_LOW, level );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_Output( PLAY_OUTPUT_CNT, &level ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_Output( PLAY_OUTPUT_3, PLAY_NULL_PTR ) );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   Play_Get_Flag() and Play_Set_FlagClear() read and clear a flag.
 *
 * \par Expected results
 * - A set flag is active, the others inactive; after the clear the flag is inactive and the other flag stays set.
 * - Invalid flag, PLAY_NULL_PTR pointer and not initialized module return an error.
 */
void Ut_Play_FlagReadAndClear_ReportsAndClearsTheFlag( void )
{
#if defined(PLAY1)
    play_FlagState_t flagState = PLAY_FLAG_INACTIVE;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_Flag( PLAY_FLAG_DIRECT_3, &flagState ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_FlagClear( PLAY_FLAG_DIRECT_3 ) );

    UtPlay_Init();
    PLAY1->FLSTAT = ( ( 1u << UT_PLAY_ISR_FLAG_A ) | ( 1u << UT_PLAY_ISR_FLAG_B ) );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_Flag( PLAY_FLAG_DIRECT_3, &flagState ) );
    TEST_ASSERT_EQUAL( PLAY_FLAG_ACTIVE, flagState );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_Flag( PLAY_FLAG_DIRECT_4, &flagState ) );
    TEST_ASSERT_EQUAL( PLAY_FLAG_INACTIVE, flagState );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_FlagClear( PLAY_FLAG_DIRECT_3 ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_Flag( PLAY_FLAG_DIRECT_3, &flagState ) );
    TEST_ASSERT_EQUAL( PLAY_FLAG_INACTIVE, flagState );
    TEST_ASSERT_EQUAL_HEX32( ( 1u << UT_PLAY_ISR_FLAG_B ), PLAY1->FLSTAT );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_Flag( PLAY_FLAG_ID_CNT, &flagState ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_Flag( PLAY_FLAG_DIRECT_3, PLAY_NULL_PTR ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_FlagClear( PLAY_FLAG_ID_CNT ) );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}

/* ================================ INTERRUPT =============================== */

/**
 * \brief   The PLAY interrupt clears every enabled flag that is set and calls the callback for it.
 *
 * \details The flags 3 and 20 are set and enabled, the flag 7 is set but not enabled.
 *
 * \par Expected results
 * - The callback is called twice, for the flag 3 and then the flag 20, the flags 3 and 20 are cleared.
 * - The flag 7 stays set and the callback is not called for it.
 */
void Ut_Play_IsrHandler_EnabledFlagsSet_ClearsAndCallsCallback( void )
{
#if defined(PLAY1)
    UtPlay_Init();
    PLAY1->FLIER  = ( ( 1u << UT_PLAY_ISR_FLAG_A ) | ( 1u << UT_PLAY_ISR_FLAG_B ) );
    PLAY1->FLSTAT = ( ( 1u << UT_PLAY_ISR_FLAG_A )  |
                      ( 1u << UT_PLAY_ISR_FLAG_B )  |
                      ( 1u << UT_PLAY_ISR_FLAG_DISABLED ) );

    utPlay_Isr();

    TEST_ASSERT_EQUAL_UINT32( UT_PLAY_CALLS_TWICE, utPlay_CallbackCnt );
    TEST_ASSERT_EQUAL( PLAY_FLAG_DIRECT_3, utPlay_CallbackFlag[ 0u ] );
    TEST_ASSERT_EQUAL( PLAY_FLAG_REGISTERED_4, utPlay_CallbackFlag[ 1u ] );
    TEST_ASSERT_EQUAL_HEX32( ( 1u << UT_PLAY_ISR_FLAG_DISABLED ), PLAY1->FLSTAT );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   The PLAY interrupt without a configured callback only clears the flag; without a flag it does nothing.
 *
 * \par Expected results
 * - Callback PLAY_NULL_PTR: the enabled flag is cleared, no call.
 * - No flag set: no call.
 */
void Ut_Play_IsrHandler_NoCallbackOrNoFlag_DoesNotCallCallback( void )
{
#if defined(PLAY1)
    play_Config_t config;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.IrqPriority  = UT_PLAY_IRQ_PRIO;
    config.FlagCallback = PLAY_NULL_PTR;
    UtPlay_Expect_Init( RCC_PERIPH_PLAY1_PCLK3 );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Init( &config ) );

    PLAY1->FLIER  = ( 1u << UT_PLAY_ISR_FLAG_A );
    PLAY1->FLSTAT = ( 1u << UT_PLAY_ISR_FLAG_A );
    utPlay_Isr();
    TEST_ASSERT_EQUAL_HEX32( UT_PLAY_REG_ZERO, PLAY1->FLSTAT );
    TEST_ASSERT_EQUAL_UINT32( 0u, utPlay_CallbackCnt );

    utPlay_Isr();
    TEST_ASSERT_EQUAL_UINT32( 0u, utPlay_CallbackCnt );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}


/**
 * \brief   The interrupt priority is passed to the NVIC and read from it.
 *
 * \par Expected results
 * - Set returns OK and passes the priority, an NVIC error becomes an error; get returns the NVIC priority,
 *   rejects a PLAY_NULL_PTR pointer and an NVIC error.
 */
void Ut_Play_IrqPriority_SetAndGet_UseTheNvic( void )
{
#if defined(PLAY1)
    play_IrqPrio_t irqPriority = 0u;

    Nvic_Set_PeriphIrq_Prio_ExpectAndReturn( NVIC_PERIPH_IRQ_PLAY1, UT_PLAY_IRQ_PRIO, NVIC_REQUEST_OK );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_IrqPriority( UT_PLAY_IRQ_PRIO ) );

    Nvic_Set_PeriphIrq_Prio_ExpectAndReturn( NVIC_PERIPH_IRQ_PLAY1, UT_PLAY_IRQ_PRIO, NVIC_REQUEST_ERROR );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_IrqPriority( UT_PLAY_IRQ_PRIO ) );

    Nvic_Get_PeriphIrq_Prio_ExpectAnyArgsAndReturn( NVIC_REQUEST_OK );
    Nvic_Get_PeriphIrq_Prio_ReturnThruPtr_irqPrio( &(nvic_IrqPrio_t){ UT_PLAY_IRQ_PRIO } );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_IrqPriority( &irqPriority ) );
    TEST_ASSERT_EQUAL_UINT8( UT_PLAY_IRQ_PRIO, irqPriority );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_IrqPriority( PLAY_NULL_PTR ) );

    Nvic_Get_PeriphIrq_Prio_ExpectAnyArgsAndReturn( NVIC_REQUEST_ERROR );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_IrqPriority( &irqPriority ) );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}

/* ================================== PINS ================================== */

/**
 * \brief   Play_InitInputGpio() and Play_InitOutputGpio() configure the pin as an alternate function.
 *
 * \par Expected results
 * - The input pin PE9 (alternate function 14) is configured with no pull, the output pin of the line (alternate
 *   function 14) with the push-pull output; the port, pin and alternate function are decoded from the list item.
 * - The unused item returns an error without any GPIO call; a GPIO error becomes an error.
 */
void Ut_Play_InitGpio_ValidPins_ConfigureAlternateFunction( void )
{
#if defined(PLAY1)
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_InitInputGpio( UT_PLAY_INPUT_PIN ) );
    TEST_ASSERT_EQUAL( GPIO_PORT_E, utPlay_GpioConfig.PortId );
    TEST_ASSERT_EQUAL( GPIO_PIN_ID_9, utPlay_GpioConfig.PinId );
    TEST_ASSERT_EQUAL( GPIO_ALT_FUNC_14, utPlay_GpioConfig.PinAltFunction );
    TEST_ASSERT_EQUAL( GPIO_PIN_MODE_ALTERNATE, utPlay_GpioConfig.PinMode );
    TEST_ASSERT_EQUAL( GPIO_PIN_PULL_NONE, utPlay_GpioConfig.PinPull );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_InitOutputGpio( UT_PLAY_OUTPUT_PIN ) );
    TEST_ASSERT_EQUAL( UT_PLAY_OUTPUT_PIN_PORT, utPlay_GpioConfig.PortId );
    TEST_ASSERT_EQUAL( UT_PLAY_OUTPUT_PIN_ID, utPlay_GpioConfig.PinId );
    TEST_ASSERT_EQUAL( GPIO_ALT_FUNC_14, utPlay_GpioConfig.PinAltFunction );
    TEST_ASSERT_EQUAL( GPIO_PIN_OUTPUT_PUSHPULL, utPlay_GpioConfig.PinOutType );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_InitInputGpio( PLAY_IN_PIN_UNUSED ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_InitOutputGpio( PLAY_OUT_PIN_UNUSED ) );
#else
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#endif
}

/* ============================ NO PERIPHERAL =============================== */

/**
 * \brief   Every function on a line without the PLAY peripheral returns the module error.
 *
 * \par Expected results
 * - Every function with a return value returns PLAY_REQUEST_ERROR and writes no output; Play_Task does nothing,
 *   the module version is returned, no mocked function is called.
 */
void Ut_Play_NoPeripheral_EveryFunctionReturnsError( void )
{
#if !defined(PLAY1)
    play_Config_t        config       = { 0 };
    play_Element_t       element      = { 0 };
    play_Input_t         input        = { 0 };
    play_State_t         playState    = PLAY_STATE_ACTIVE;
    play_FunctionState_t lockState    = PLAY_FUNCTION_ACTIVE;
    play_Level_t         level        = PLAY_LEVEL_HIGH;
    play_FlagState_t     flagState    = PLAY_FLAG_ACTIVE;
    play_IrqPrio_t       irqPriority  = 1u;
    const play_ModuleVersion_t version = Play_Get_ModuleVersion();

    TEST_ASSERT_EQUAL_UINT8( UT_PLAY_VERSION_MAJOR, version.Major );
    Play_Task();
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Init( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Deinit() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_DefaultConfig( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Element( PLAY_ELEMENT_0, &element ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_Element( PLAY_ELEMENT_0, &element ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_InputConditioning( PLAY_INPUT_0, &input ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Lock() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_LockState( &lockState ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Active() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Inactive() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_State( &playState ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_SoftwareInput( PLAY_SOFTWARE_INPUT_0, PLAY_LEVEL_HIGH ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_Output( PLAY_OUTPUT_0, &level ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_Flag( PLAY_FLAG_DIRECT_0, &flagState ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_FlagClear( PLAY_FLAG_DIRECT_0 ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_IrqPriority( irqPriority ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Get_IrqPriority( &irqPriority ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_InitInputGpio( PLAY_IN_PIN_UNUSED ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_InitOutputGpio( PLAY_OUT_PIN_UNUSED ) );
    TEST_ASSERT_EQUAL( PLAY_LEVEL_HIGH, level );
    TEST_ASSERT_EQUAL( PLAY_FLAG_ACTIVE, flagState );
    TEST_ASSERT_EQUAL( PLAY_STATE_ACTIVE, playState );
#else
    TEST_IGNORE_MESSAGE( "MCU with PLAY" );
#endif
}

/* =========================== LOCAL FUNCTIONS ============================== */

/** Flag callback: counts the calls and stores the flags in the order of the calls */
static void UtPlay_FlagCallback( play_FlagId_t flagId )
{
    if( PLAY_FLAG_ID_CNT > utPlay_CallbackCnt )
    {
        utPlay_CallbackFlag[ utPlay_CallbackCnt ] = flagId;
    }
    else
    {
        /* No space for the flag */
    }

    utPlay_CallbackCnt++;
}

#if defined(PLAY1)

/**
 * HW model: the configuration registers ignore writes while PLAY_CFGCR.UNLOCK = 0, the write-1-to-act registers
 * (PLAY_FLCLR, PLAY_SWINSET, PLAY_SWINCLR) act on the flags and on PLAY_SWIN.
 */
static void UtPlay_HwModel( void )
{
    const uint32_t unlocked = ( PLAY1->CFGCR & PLAY_CFGCR_UNLOCK );

    for( uint32_t idx = 0u; PLAY_ELEMENT_CNT > idx; idx++ )
    {
        if( 0u != unlocked )
        {
            utPlay_ShadowFilt[ idx ] = PLAY1->FILTCFG[ idx ];
            utPlay_ShadowLe1[ idx ]  = PLAY1->LECFG1[ idx ];
            utPlay_ShadowLe2[ idx ]  = PLAY1->LECFG2[ idx ];
            utPlay_ShadowOut[ idx ]  = PLAY1->OUTCFG[ idx ];
        }
        else
        {
            PLAY1->FILTCFG[ idx ] = utPlay_ShadowFilt[ idx ];
            PLAY1->LECFG1[ idx ]  = utPlay_ShadowLe1[ idx ];
            PLAY1->LECFG2[ idx ]  = utPlay_ShadowLe2[ idx ];
            PLAY1->OUTCFG[ idx ]  = utPlay_ShadowOut[ idx ];
        }
    }

    PLAY1->FLSTAT  &= ~PLAY1->FLCLR;
    PLAY1->FLCLR    = 0u;
    PLAY1->SWIN    |= PLAY1->SWINSET;
    PLAY1->SWINSET  = 0u;
    PLAY1->SWIN    &= ~PLAY1->SWINCLR;
    PLAY1->SWINCLR  = 0u;
}


/** HW model: PLAY_CFGCR.UNLOCK never takes the value 1 */
static void UtPlay_HwModelStuckLocked( void )
{
    PLAY1->CFGCR &= ~PLAY_CFGCR_UNLOCK;
}


/** HW model: PLAY_LECFG2 of the element 0 is always 0 (write ignored), the rest as the normal model */
static void UtPlay_HwModelIgnoreElement0( void )
{
    UtPlay_HwModel();
    PLAY1->LECFG2[ PLAY_ELEMENT_0 ] = 0u;
}


/** Expects the calls of Play_Init() with the default priority of the tests */
static void UtPlay_Expect_Init( rcc_PeriphId_t rccId )
{
    Rcc_Set_PeriphActive_ExpectAndReturn( rccId, RCC_REQUEST_OK );
    Nvic_Set_PeriphIrq_Prio_ExpectAndReturn( NVIC_PERIPH_IRQ_PLAY1, UT_PLAY_IRQ_PRIO, NVIC_REQUEST_OK );
    Nvic_Set_PeriphIrq_Active_ExpectAndReturn( NVIC_PERIPH_IRQ_PLAY1, NVIC_REQUEST_OK );
}


/** Initializes the module (PCLK3 source, callback \ref UtPlay_FlagCallback) */
static void UtPlay_Init( void )
{
    play_Config_t config;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    config.IrqPriority  = UT_PLAY_IRQ_PRIO;
    config.FlagCallback = UtPlay_FlagCallback;

    UtPlay_Expect_Init( RCC_PERIPH_PLAY1_PCLK3 );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Init( &config ) );
}


/** Initializes the module and starts the array with the default configuration */
static void UtPlay_Init_Started( void )
{
    play_Config_t config;

    UtPlay_Init();
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Config( &config ) );
}


/** Stub of Nvic_Set_PeriphIrq_Handler - stores the registered PLAY interrupt handler */
static nvic_RequestState_t UtPlay_NvicSetHandlerStub( nvic_PeriphIrqList_t irqId,
                                                      const nvic_IsrCallback_t irqHandler,
                                                      int callCnt )
{
    (void)callCnt;

    TEST_ASSERT_EQUAL( NVIC_PERIPH_IRQ_PLAY1, irqId );

    utPlay_Isr = irqHandler;

    return ( NVIC_REQUEST_OK );
}


/** Stub of Gpio_Init - stores the configuration of the pin */
static gpio_RequestState_t UtPlay_GpioInitStub( gpio_Config_t * gpioConfig, int callCnt )
{
    (void)callCnt;

    utPlay_GpioConfig = *gpioConfig;

    return ( GPIO_REQUEST_OK );
}

#endif /* PLAY1 */
