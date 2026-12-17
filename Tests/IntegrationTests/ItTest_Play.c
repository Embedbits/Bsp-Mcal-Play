/**
 * \author Mr.Nobody
 * \file ItTest_Play.c
 * \ingroup Play
 * \brief Integration tests of the programmable logic array (PLAY) module on target.
 *
 * Play module runs on the MCU together with the real PLAY hardware (RM0517 chapter 24), RCC and NVIC. The logic is
 * driven only by the software inputs and observed through the output status register (Play_Get_Output) and the
 * flags, so the tests need no wiring and no pin: the truth tables of single and cascaded elements, the latch with
 * the feedback of its own output, the register clocked by the write of the software inputs, the flag with the
 * interrupt and with polling, and the lock of the configuration.
 *
 * Used resources:
 * - PLAY (the kernel clock is the APB3 clock), the interrupt line of the PLAY
 * - lines without the PLAY: all tests are ignored
 * - no external wiring, no board of the IT agent has the PLAY: the tests were compiled and linked, they were NOT run
 *   on hardware
 *
 * \note Waiting is bounded by number of loop iterations (no reference timer),
 *       limits are set with large margin for the default system clock.
 */

/* ============================= INCLUDES =================================== */
#include "unity.h"                          /* Unity testing framework        */
#include "IntegrationTesting.h"             /* Integration testing on target  */
#include "Play_Port.h"                      /* Module under test              */
#include "Stm32.h"                          /* Presence of PLAY               */
/* ============================= TYPEDEFS =================================== */

/* ======================= FORWARD DECLARATIONS ============================= */

#if defined(PLAY1)
static void ItPlay_Callback          ( play_FlagId_t flagId );
static void ItPlay_Get_Config        ( play_Config_t * const config );
static void ItPlay_Start             ( const play_Config_t * const config );
static void ItPlay_Set_Software      ( play_SoftwareInput_t inputId, play_Level_t level );
static void ItPlay_Expect_Output     ( play_OutputId_t outputId, play_Level_t expected );
#endif /* PLAY1 */

/* ========================= SYMBOLIC CONSTANTS ============================= */

/** Interrupt priority used by tests */
#define IT_PLAY_IRQ_PRIO                    ( 5u )

/** Bounded wait of the tests (loop iterations, the play clock is the APB3 clock) */
#define IT_PLAY_WAIT_LOOPS                  ( 100000u )

/** Truth table out = in0 (the table of a register that takes over the input 0) */
#define IT_PLAY_LUT_COPY_INPUT0             ( 0xAAAAu )

/** Index of the third input of an element */
#define IT_PLAY_INPUT_IDX_2                 ( 2u )

/** Count of the calls expected once */
#define IT_PLAY_CALLS_ONCE                  ( 1u )

/** Input pin used by the pin test (exists on every line with the PLAY) */
#define IT_PLAY_INPUT_PIN                   PLAY_IN12_PIN_PE9

/* ========================== LOCAL VARIABLES =============================== */

#if defined(PLAY1)

/** Count of the calls of \ref ItPlay_Callback */
static volatile uint32_t itPlay_CallbackCnt;

/** Flag passed to the last call of \ref ItPlay_Callback */
static volatile play_FlagId_t itPlay_CallbackFlag;

#endif /* PLAY1 */

/* ============================ TEST FIXTURE ================================ */

void setUp( void )
{
#if defined(PLAY1)
    itPlay_CallbackCnt  = 0u;
    itPlay_CallbackFlag = PLAY_FLAG_ID_CNT;
#endif /* PLAY1 */
}


void tearDown( void )
{
    /* Target is reset between the test cases */
}

/* =========================== TRUTH TABLES ================================= */

/**
 * \brief   A single element with the table AND2 on two software inputs follows the truth table.
 *
 * \par Expected results
 * - Ignored on a line without the PLAY.
 * - The output 0 (direct output of the element 0) is high only when both software inputs are high.
 */
void It_Play_SingleElement_And2OnSoftwareInputs_FollowsTheTruthTable( void )
{
#if !defined(PLAY1)
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#else
    play_Config_t config;

    ItPlay_Get_Config( &config );
    config.Element[ PLAY_ELEMENT_0 ].Lut         = PLAY_LUT_AND2;
    config.Element[ PLAY_ELEMENT_0 ].Input[ 0u ] = PLAY_SRC_SOFTWARE_0;
    config.Element[ PLAY_ELEMENT_0 ].Input[ 1u ] = PLAY_SRC_SOFTWARE_1;
    ItPlay_Start( &config );

    ItPlay_Expect_Output( PLAY_OUTPUT_0, PLAY_LEVEL_LOW );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_0, PLAY_LEVEL_HIGH );
    ItPlay_Expect_Output( PLAY_OUTPUT_0, PLAY_LEVEL_LOW );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_1, PLAY_LEVEL_HIGH );
    ItPlay_Expect_Output( PLAY_OUTPUT_0, PLAY_LEVEL_HIGH );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_0, PLAY_LEVEL_LOW );
    ItPlay_Expect_Output( PLAY_OUTPUT_0, PLAY_LEVEL_LOW );
#endif /* !PLAY1 */
}


/**
 * \brief   Two cascaded elements combine three software inputs: ( in0 XOR in1 ) AND in2.
 *
 * \par Expected results
 * - The element 1 takes the direct output of the element 0 (visible to it), the output 1 follows the expression.
 */
void It_Play_CascadedElements_XorThenAnd_FollowsTheExpression( void )
{
#if !defined(PLAY1)
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#else
    play_Config_t config;

    ItPlay_Get_Config( &config );
    config.Element[ PLAY_ELEMENT_0 ].Lut         = PLAY_LUT_XOR2;
    config.Element[ PLAY_ELEMENT_0 ].Input[ 0u ] = PLAY_SRC_SOFTWARE_0;
    config.Element[ PLAY_ELEMENT_0 ].Input[ 1u ] = PLAY_SRC_SOFTWARE_1;
    config.Element[ PLAY_ELEMENT_1 ].Lut         = PLAY_LUT_AND2;
    config.Element[ PLAY_ELEMENT_1 ].Input[ 0u ] = PLAY_SRC_DIRECT_0;
    config.Element[ PLAY_ELEMENT_1 ].Input[ 1u ] = PLAY_SRC_SOFTWARE_2;
    config.Output[ PLAY_OUTPUT_1 ]               = PLAY_OUT_SRC_DIRECT_1;
    ItPlay_Start( &config );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_2, PLAY_LEVEL_HIGH );
    ItPlay_Expect_Output( PLAY_OUTPUT_1, PLAY_LEVEL_LOW );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_0, PLAY_LEVEL_HIGH );
    ItPlay_Expect_Output( PLAY_OUTPUT_1, PLAY_LEVEL_HIGH );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_1, PLAY_LEVEL_HIGH );
    ItPlay_Expect_Output( PLAY_OUTPUT_1, PLAY_LEVEL_LOW );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_0, PLAY_LEVEL_LOW );
    ItPlay_Expect_Output( PLAY_OUTPUT_1, PLAY_LEVEL_HIGH );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_2, PLAY_LEVEL_LOW );
    ItPlay_Expect_Output( PLAY_OUTPUT_1, PLAY_LEVEL_LOW );
#endif /* !PLAY1 */
}


/**
 * \brief   The latch (feedback of the element's own output) holds its state until it is cleared by the software.
 *
 * \par Expected results
 * - Software input 0 sets the output, the output stays high after the input falls, software input 1 clears it
 *   and it stays low after that input falls.
 */
void It_Play_SetResetLatch_HoldsTheStateUntilReleased( void )
{
#if !defined(PLAY1)
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#else
    play_Config_t config;

    ItPlay_Get_Config( &config );
    config.Element[ PLAY_ELEMENT_0 ].Lut         = PLAY_LUT_SET_RESET_LATCH;
    config.Element[ PLAY_ELEMENT_0 ].Input[ 0u ] = PLAY_SRC_SOFTWARE_0;
    config.Element[ PLAY_ELEMENT_0 ].Input[ 1u ] = PLAY_SRC_SOFTWARE_1;
    config.Element[ PLAY_ELEMENT_0 ].Input[ IT_PLAY_INPUT_IDX_2 ] = PLAY_SRC_DIRECT_0;
    ItPlay_Start( &config );

    ItPlay_Expect_Output( PLAY_OUTPUT_0, PLAY_LEVEL_LOW );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_0, PLAY_LEVEL_HIGH );
    ItPlay_Expect_Output( PLAY_OUTPUT_0, PLAY_LEVEL_HIGH );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_0, PLAY_LEVEL_LOW );
    ItPlay_Expect_Output( PLAY_OUTPUT_0, PLAY_LEVEL_HIGH );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_1, PLAY_LEVEL_HIGH );
    ItPlay_Expect_Output( PLAY_OUTPUT_0, PLAY_LEVEL_LOW );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_1, PLAY_LEVEL_LOW );
    ItPlay_Expect_Output( PLAY_OUTPUT_0, PLAY_LEVEL_LOW );
#endif /* !PLAY1 */
}


/**
 * \brief   A register clocked by the write of the software inputs takes over its input at the write.
 *
 * \par Expected results
 * - The registered output of the element 2 (the input 0 = software input 4, clock enable = write of the software
 *   inputs) follows the software input 4 after every write.
 */
void It_Play_RegisteredElement_ClockedBySoftwareWrite_TakesOverTheInput( void )
{
#if !defined(PLAY1)
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#else
    play_Config_t config;

    ItPlay_Get_Config( &config );
    config.Element[ PLAY_ELEMENT_2 ].Lut         = IT_PLAY_LUT_COPY_INPUT0;
    config.Element[ PLAY_ELEMENT_2 ].Input[ 0u ] = PLAY_SRC_SOFTWARE_4;
    config.Element[ PLAY_ELEMENT_2 ].ClockEnable = PLAY_CE_SOFTWARE_WRITE;
    config.Output[ PLAY_OUTPUT_2 ]               = PLAY_OUT_SRC_REGISTERED_2;
    ItPlay_Start( &config );

    ItPlay_Expect_Output( PLAY_OUTPUT_2, PLAY_LEVEL_LOW );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_4, PLAY_LEVEL_HIGH );
    ItPlay_Expect_Output( PLAY_OUTPUT_2, PLAY_LEVEL_HIGH );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_4, PLAY_LEVEL_LOW );
    ItPlay_Expect_Output( PLAY_OUTPUT_2, PLAY_LEVEL_LOW );
#endif /* !PLAY1 */
}

/* ================================ FLAGS =================================== */

/**
 * \brief   A rising edge of an element output sets its flag, the flag is read and cleared by polling.
 *
 * \par Expected results
 * - The flag of the direct output of the element 0 is inactive, becomes active after the rising edge and is
 *   inactive again after Play_Set_FlagClear.
 */
void It_Play_Flag_RisingEdge_IsSetAndClearedByPolling( void )
{
#if !defined(PLAY1)
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#else
    play_Config_t    config;
    play_FlagState_t flagState = PLAY_FLAG_INACTIVE;

    ItPlay_Get_Config( &config );
    config.Element[ PLAY_ELEMENT_0 ].Lut                   = IT_PLAY_LUT_COPY_INPUT0;
    config.Element[ PLAY_ELEMENT_0 ].Input[ 0u ]           = PLAY_SRC_SOFTWARE_0;
    config.Flag[ PLAY_FLAG_DIRECT_0 ].Edge                 = PLAY_FLAG_EDGE_RISING;
    config.Flag[ PLAY_FLAG_DIRECT_0 ].IrqEnable            = PLAY_FUNCTION_INACTIVE;
    ItPlay_Start( &config );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_Flag( PLAY_FLAG_DIRECT_0, &flagState ) );
    TEST_ASSERT_EQUAL( PLAY_FLAG_INACTIVE, flagState );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_0, PLAY_LEVEL_HIGH );

    for( uint32_t idx = 0u; IT_PLAY_WAIT_LOOPS > idx; idx++ )
    {
        if( PLAY_FLAG_ACTIVE != flagState )
        {
            TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_Flag( PLAY_FLAG_DIRECT_0, &flagState ) );
        }
        else
        {
            /* Flag is set, the wait is over */
        }
    }

    TEST_ASSERT_EQUAL( PLAY_FLAG_ACTIVE, flagState );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_FlagClear( PLAY_FLAG_DIRECT_0 ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_Flag( PLAY_FLAG_DIRECT_0, &flagState ) );
    TEST_ASSERT_EQUAL( PLAY_FLAG_INACTIVE, flagState );
#endif /* !PLAY1 */
}


/**
 * \brief   A rising edge of an element output with the enabled interrupt calls the flag callback once.
 *
 * \par Expected results
 * - The callback is called once with the flag of the direct output of the element 0 and the flag is cleared.
 */
void It_Play_Flag_RisingEdgeWithInterrupt_CallsTheCallbackOnce( void )
{
#if !defined(PLAY1)
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#else
    play_Config_t    config;
    play_FlagState_t flagState = PLAY_FLAG_ACTIVE;

    ItPlay_Get_Config( &config );
    config.Element[ PLAY_ELEMENT_0 ].Lut                   = IT_PLAY_LUT_COPY_INPUT0;
    config.Element[ PLAY_ELEMENT_0 ].Input[ 0u ]           = PLAY_SRC_SOFTWARE_0;
    config.Flag[ PLAY_FLAG_DIRECT_0 ].Edge                 = PLAY_FLAG_EDGE_RISING;
    config.Flag[ PLAY_FLAG_DIRECT_0 ].IrqEnable            = PLAY_FUNCTION_ACTIVE;
    ItPlay_Start( &config );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_0, PLAY_LEVEL_HIGH );

    for( uint32_t idx = 0u; IT_PLAY_WAIT_LOOPS > idx; idx++ )
    {
        /* The interrupt calls the callback, the count is checked below (bounded wait) */
    }

    TEST_ASSERT_EQUAL_UINT32( IT_PLAY_CALLS_ONCE, itPlay_CallbackCnt );
    TEST_ASSERT_EQUAL( PLAY_FLAG_DIRECT_0, itPlay_CallbackFlag );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_Flag( PLAY_FLAG_DIRECT_0, &flagState ) );
    TEST_ASSERT_EQUAL( PLAY_FLAG_INACTIVE, flagState );
#endif /* !PLAY1 */
}

/* ================================= LOCK =================================== */

/**
 * \brief   The lock freezes the configuration, the software inputs still work.
 *
 * \par Expected results
 * - After Play_Set_Lock the lock state is active, Play_Set_Config, Play_Set_Inactive and Play_Set_Element return
 *   an error and the logic keeps running (the output still follows the software input).
 */
void It_Play_Lock_FreezesTheConfigurationAndTheLogicKeepsRunning( void )
{
#if !defined(PLAY1)
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#else
    play_Config_t        config;
    play_Element_t       element;
    play_FunctionState_t lockState = PLAY_FUNCTION_INACTIVE;

    ItPlay_Get_Config( &config );
    config.Element[ PLAY_ELEMENT_0 ].Lut         = IT_PLAY_LUT_COPY_INPUT0;
    config.Element[ PLAY_ELEMENT_0 ].Input[ 0u ] = PLAY_SRC_SOFTWARE_0;
    ItPlay_Start( &config );

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Lock() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_LockState( &lockState ) );
    TEST_ASSERT_EQUAL( PLAY_FUNCTION_ACTIVE, lockState );

    element = config.Element[ PLAY_ELEMENT_0 ];
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Config( &config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Inactive() );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_ERROR, Play_Set_Element( PLAY_ELEMENT_0, &element ) );

    ItPlay_Set_Software( PLAY_SOFTWARE_INPUT_0, PLAY_LEVEL_HIGH );
    ItPlay_Expect_Output( PLAY_OUTPUT_0, PLAY_LEVEL_HIGH );
#endif /* !PLAY1 */
}

/* ================================= PINS =================================== */

/**
 * \brief   An input pin of the PLAY is configured as the alternate function.
 *
 * \par Expected results
 * - Play_InitInputGpio of the pin PE9 (input 12) returns PLAY_REQUEST_OK (the signal itself is not measured, it
 *   needs a fixture that no board has).
 */
void It_Play_InitInputGpio_ValidPin_ReturnsOk( void )
{
#if !defined(PLAY1)
    TEST_IGNORE_MESSAGE( "MCU without PLAY" );
#else
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_InitInputGpio( IT_PLAY_INPUT_PIN ) );
#endif /* !PLAY1 */
}

/* =========================== LOCAL FUNCTIONS ============================== */

#if defined(PLAY1)

/** Flag callback of the PLAY interrupt */
static void ItPlay_Callback( play_FlagId_t flagId )
{
    itPlay_CallbackFlag = flagId;
    itPlay_CallbackCnt++;
}


/** Default configuration with the flag callback of the tests */
static void ItPlay_Get_Config( play_Config_t * const config )
{
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_DefaultConfig( config ) );

    config->IrqPriority  = IT_PLAY_IRQ_PRIO;
    config->FlagCallback = ItPlay_Callback;
}


/** Initializes the module, loads the configuration and starts the array */
static void ItPlay_Start( const play_Config_t * const config )
{
    play_State_t playState = PLAY_STATE_INACTIVE;

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Init( config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_Config( config ) );
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Get_State( &playState ) );
    TEST_ASSERT_EQUAL( PLAY_STATE_ACTIVE, playState );
}


/** Sets a software input */
static void ItPlay_Set_Software( play_SoftwareInput_t inputId, play_Level_t level )
{
    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, Play_Set_SoftwareInput( inputId, level ) );
}


/** Waits (bounded) until an output has the expected level and checks it */
static void ItPlay_Expect_Output( play_OutputId_t outputId, play_Level_t expected )
{
    play_Level_t        level = PLAY_LEVEL_LOW;
    play_RequestState_t state = Play_Get_Output( outputId, &level );

    for( uint32_t idx = 0u; IT_PLAY_WAIT_LOOPS > idx; idx++ )
    {
        if( ( PLAY_REQUEST_OK != state ) ||
            ( expected        != level )    )
        {
            state = Play_Get_Output( outputId, &level );
        }
        else
        {
            /* Output has the expected level, the wait is over */
        }
    }

    TEST_ASSERT_EQUAL( PLAY_REQUEST_OK, state );
    TEST_ASSERT_EQUAL( expected, level );
}

#endif /* PLAY1 */
