/**
 * \author Mr.Nobody
 * \file Play.c
 * \ingroup Play
 * \brief Play module functionality.
 *
 * Programmable logic array (PLAY) of the STM32H5E / H5F lines (STM32H543 / H553 are only compiled, RM0517 chapter 24).
 * The module applies a configuration in the safe order (the array is unlocked, the filters, the elements, the
 * outputs and the flags are written and read back, the array is started), accepts only the references the hardware
 * has (the direct output of an element is visible only to the elements after it in the cascade, RM Table 199) and
 * serves the flag interrupt.
 *
 * On a device without the PLAY peripheral (every line except the H543 / H553 / H5E4 / H5E5 / H5F4 / H5F5) every
 * function checks the peripheral macro and returns the module error value (\ref Play_Get_ModuleVersion still
 * returns the version), so no separate stub file is needed.
 *
 * The lock of \ref Play_Set_Lock is a lock of the module: the hardware bit PLAY_CFGCR.UNLOCK is cleared by
 * \ref Play_Set_Active and can be set again by software, so the module refuses every later write of the
 * configuration (and the stop of the array) until the next reset.
 *
 */
/* ============================== INCLUDES ================================== */
#include "Play.h"                           /* Shared constants               */
#include "Play_Port.h"                      /* Own port file include          */
#include "Play_Types.h"                     /* Module types definitions       */
#include "Play_Reg.h"                       /* Register access                */
#include "Gpio_Port.h"                      /* GPIO handler functionality     */
#include "Nvic_Port.h"                      /* NVIC handler functionality     */
#include "Rcc_Port.h"                       /* RCC handler functionality      */
#include "Stm32.h"                          /* PLAY registers definition      */
/* ============================== TYPEDEFS ================================== */

/** \brief Current module version (common to every family) */
#define PLAY_MODULE_VERSION_MAJOR           ( 1u )
#define PLAY_MODULE_VERSION_MINOR           ( 0u )
#define PLAY_MODULE_VERSION_PATCH           ( 0u )

#if defined(PLAY1)

/** \brief Runtime data of the module */
typedef struct
{
    play_FunctionState_t InitState;    /**< \ref Play_Init was called and succeeded     */
    play_State_t         State;        /**< Module state                                */
    play_FunctionState_t LockState;    /**< Configuration is locked by \ref Play_Set_Lock */
    rcc_PeriphId_t       ClkId;        /**< Rcc identifier of the active kernel clock   */
    play_FlagCallback_t  FlagCallback; /**< Callback of the flags                       */
}   play_RuntimeData_t;

/* ======================== FORWARD DECLARATIONS ============================ */

static play_RequestState_t Play_Check_Element     ( play_ElementId_t elementId,
                                                    const play_Element_t * const element,
                                                    play_RegElement_t * const regElement );
static play_RequestState_t Play_Check_Config      ( const play_Config_t * const playConfig );
static play_RequestState_t Play_Get_SourceCode    ( play_ElementId_t elementId,
                                                    play_Source_t source,
                                                    uint32_t * const code );
static play_RequestState_t Play_Get_ClockCode     ( play_ElementId_t elementId,
                                                    play_ClockEnable_t clockEnable,
                                                    uint32_t * const code );
static play_RequestState_t Play_Write_Config      ( const play_Config_t * const playConfig );
static play_RequestState_t Play_Write_Flags       ( const play_Config_t * const playConfig );
static play_RequestState_t Play_Set_ModuleIrq     ( play_IrqPrio_t irqPriority );
static void                Play_Release           ( void );
static void                Play_IsrHandler        ( void );

/* ========================== SYMBOLIC CONSTANTS ============================ */

/** \brief Default interrupt priority proposed by \ref Play_Get_DefaultConfig */
#define PLAY_DEFAULT_IRQ_PRIO               ( 7u )

/** \brief Register value without any bit set */
#define PLAY_BITS_CLEAR                     ( 0u )

/** \brief Value of a single bit set in the lowest position */
#define PLAY_BIT_ONE                        ( 1u )

/** \brief Last code of the clock enable selections that does not select a signal (RM Table 200, codes 0 to 2) */
#define PLAY_CE_LAST_FIXED_CODE             ( PLAY_CE_SOFTWARE_WRITE )

/** \brief Direct outputs seen by an element, bit k = the output of the element k (see \ref play_DirectVisible) */
#define PLAY_VISIBLE_ELEMENT_0              ( 0x0001u ) /* Element 0: 0                       */
#define PLAY_VISIBLE_ELEMENT_1              ( 0x1113u ) /* Element 1: 0, 1, 4, 8, 12          */
#define PLAY_VISIBLE_ELEMENT_2              ( 0x3337u ) /* Element 2: 0-2, 4, 5, 8, 9, 12, 13 */
#define PLAY_VISIBLE_ELEMENT_3              ( 0x777Fu ) /* Element 3: 0-6, 8-10, 12-14        */
#define PLAY_VISIBLE_ELEMENT_4              ( 0x0010u ) /* Element 4: 4                       */
#define PLAY_VISIBLE_ELEMENT_5              ( 0x1131u ) /* Element 5: 0, 4, 5, 8, 12          */
#define PLAY_VISIBLE_ELEMENT_6              ( 0x3373u ) /* Element 6: 0, 1, 4-6, 8, 9, 12, 13 */
#define PLAY_VISIBLE_ELEMENT_7              ( 0x77F7u ) /* Element 7: 0-2, 4-10, 12-14        */
#define PLAY_VISIBLE_ELEMENT_8              ( 0x0100u ) /* Element 8: 8                       */
#define PLAY_VISIBLE_ELEMENT_9              ( 0x1311u ) /* Element 9: 0, 4, 8, 9, 12          */
#define PLAY_VISIBLE_ELEMENT_10             ( 0x3733u ) /* Element 10: 0, 1, 4, 5, 8-10, 12, 13 */
#define PLAY_VISIBLE_ELEMENT_11             ( 0x7F77u ) /* Element 11: 0-2, 4-6, 8-14         */
#define PLAY_VISIBLE_ELEMENT_12             ( 0x1000u ) /* Element 12: 12                     */
#define PLAY_VISIBLE_ELEMENT_13             ( 0x3111u ) /* Element 13: 0, 4, 8, 12, 13        */
#define PLAY_VISIBLE_ELEMENT_14             ( 0x7333u ) /* Element 14: 0, 1, 4, 5, 8, 9, 12-14 */
#define PLAY_VISIBLE_ELEMENT_15             ( 0xF377u ) /* Element 15: 0-2, 4-6, 8, 9, 12-15  */

/* =============================== MACROS =================================== */

/* ========================== EXPORTED VARIABLES ============================ */

/* =========================== LOCAL VARIABLES ============================== */

/** \brief Runtime data of the module */
static play_RuntimeData_t play_Runtime =
{
    .InitState    = PLAY_FUNCTION_INACTIVE,
    .State        = PLAY_STATE_UNINIT,
    .LockState    = PLAY_FUNCTION_INACTIVE,
    .ClkId        = RCC_PERIPH_ID_CNT,
    .FlagCallback = PLAY_NULL_PTR
};

/** \brief Rcc identifier of every kernel clock source (RCC_PERIPH_ID_CNT = the line does not have it) */
static const rcc_PeriphId_t play_ClkSrcToRcc[ PLAY_CLK_SRC_CNT ] =
{
    RCC_PERIPH_PLAY1_PCLK3, /* PLAY_CLK_SRC_PCLK3 */
    RCC_PERIPH_PLAY1_PLL2P, /* PLAY_CLK_SRC_PLL2P */
#if defined(RCC_CR_PLL3ON)
    RCC_PERIPH_PLAY1_PLL3R, /* PLAY_CLK_SRC_PLL3R */
#else
    RCC_PERIPH_ID_CNT,      /* PLAY_CLK_SRC_PLL3R, the line does not have the PLL3 */
#endif /* RCC_CR_PLL3ON */
    RCC_PERIPH_PLAY1_LSE,   /* PLAY_CLK_SRC_LSE   */
    RCC_PERIPH_PLAY1_LSI,   /* PLAY_CLK_SRC_LSI   */
    RCC_PERIPH_PLAY1_CLKP,  /* PLAY_CLK_SRC_CLKP  */
    RCC_PERIPH_ID_CNT       /* PLAY_CLK_SRC_UNUSED */
};

/**
 * \brief Direct outputs of the elements visible to every element (RM Table 199 and Figure 145).
 *
 * Bit k of the mask of the element n is set when the element n can use the direct output of the element k as an
 * input: the elements are cascaded left to right inside a group of four and a group can use the elements of the
 * groups before it. Every other direct output reads logic 0 on that element and is therefore refused.
 */
static const uint16_t play_DirectVisible[ PLAY_ELEMENT_CNT ] =
{
    PLAY_VISIBLE_ELEMENT_0,
    PLAY_VISIBLE_ELEMENT_1,
    PLAY_VISIBLE_ELEMENT_2,
    PLAY_VISIBLE_ELEMENT_3,
    PLAY_VISIBLE_ELEMENT_4,
    PLAY_VISIBLE_ELEMENT_5,
    PLAY_VISIBLE_ELEMENT_6,
    PLAY_VISIBLE_ELEMENT_7,
    PLAY_VISIBLE_ELEMENT_8,
    PLAY_VISIBLE_ELEMENT_9,
    PLAY_VISIBLE_ELEMENT_10,
    PLAY_VISIBLE_ELEMENT_11,
    PLAY_VISIBLE_ELEMENT_12,
    PLAY_VISIBLE_ELEMENT_13,
    PLAY_VISIBLE_ELEMENT_14,
    PLAY_VISIBLE_ELEMENT_15
};

#endif /* PLAY1 */

/* ========================= EXPORTED FUNCTIONS ============================= */

/**
 * \brief Returns the current version of the module.
 *
 * \return The module version
 */
play_ModuleVersion_t Play_Get_ModuleVersion( void )
{
    const play_ModuleVersion_t retVersion =
    {
        .Major = PLAY_MODULE_VERSION_MAJOR,
        .Minor = PLAY_MODULE_VERSION_MINOR,
        .Patch = PLAY_MODULE_VERSION_PATCH
    };

    return ( retVersion );
}


/**
 * \brief Initializes the module: enables the clock, unlocks the configuration and configures the NVIC interrupt.
 *
 * Only the kernel clock, the interrupt priority and the flag callback of the configuration are used here, the
 * logic is loaded by \ref Play_Set_Config. Verifies the result at the end (PLAY_CFGCR.UNLOCK read-back); on
 * failure the clock and the interrupt are released and an error is returned.
 *
 * \param playConfig [in]: Pointer to the configuration structure
 * \return \ref PLAY_REQUEST_OK on success, \ref PLAY_REQUEST_ERROR otherwise
 */
play_RequestState_t Play_Init( const play_Config_t * const playConfig )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( ( PLAY_NULL_PTR          != playConfig             ) &&
        ( PLAY_CLK_SRC_UNUSED    >  playConfig->ClkSource  ) &&
        ( PLAY_FUNCTION_INACTIVE == play_Runtime.InitState )    )
    {
        const rcc_PeriphId_t clkId = play_ClkSrcToRcc[ playConfig->ClkSource ];

        if( RCC_PERIPH_ID_CNT != clkId )
        {
            const rcc_RequestState_t clockState = Rcc_Set_PeriphActive( clkId );

            if( RCC_REQUEST_OK == clockState )
            {
                play_Runtime.ClkId = clkId;
                retState           = Play_Reg_Set_Unlock( PLAY_FUNCTION_ACTIVE );

                if( PLAY_REQUEST_OK == retState )
                {
                    play_Runtime.FlagCallback = playConfig->FlagCallback;
                    retState                  = Play_Set_ModuleIrq( playConfig->IrqPriority );
                }
                else
                {
                    /* Previous step failed, no action required */
                }

                if( PLAY_REQUEST_OK == retState )
                {
                    play_Runtime.InitState = PLAY_FUNCTION_ACTIVE;
                    play_Runtime.State     = PLAY_STATE_INACTIVE;
                    play_Runtime.LockState = PLAY_FUNCTION_INACTIVE;
                }
                else
                {
                    /* Initialization failed, the clock and the interrupt are released */
                    Play_Release();
                }
            }
            else
            {
                /* Clock could not be enabled, nothing else is touched */
                retState = PLAY_REQUEST_ERROR;
            }
        }
        else
        {
            /* The line does not have the requested clock source */
            retState = PLAY_REQUEST_ERROR;
        }
    }
    else
    {
        /* Invalid configuration or the module is already initialized */
        retState = PLAY_REQUEST_ERROR;
    }
#else
    (void)playConfig;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Deinitializes the module: disables the flag interrupts, the NVIC line and the clock.
 *
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR when the module is not initialized, is locked, or on a
 *         device without the PLAY peripheral
 */
play_RequestState_t Play_Deinit( void )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( ( PLAY_FUNCTION_ACTIVE   == play_Runtime.InitState ) &&
        ( PLAY_FUNCTION_INACTIVE == play_Runtime.LockState )    )
    {
        Play_Release();
        retState = PLAY_REQUEST_OK;
    }
    else
    {
        /* Module is not initialized or the configuration is locked */
        retState = PLAY_REQUEST_ERROR;
    }
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Serves the module in the main loop.
 *
 * The flags are served by the PLAY interrupt, there is nothing to poll.
 */
void Play_Task( void )
{
    return;
}


/**
 * \brief Fills the configuration with the default values: kernel clock PCLK3, every element is the constant 0
 *        function with its register clocked at every cycle, inputs from the pins without filter, output n from
 *        the direct output of the element n, flags set by the rising edge without interrupt.
 *
 * \param playConfig [out]: Pointer to the configuration to fill
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for a PLAY_NULL_PTR pointer or a device without the PLAY
 */
play_RequestState_t Play_Get_DefaultConfig( play_Config_t * const playConfig )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( PLAY_NULL_PTR != playConfig )
    {
        playConfig->ClkSource    = PLAY_CLK_SRC_PCLK3;
        playConfig->IrqPriority  = PLAY_DEFAULT_IRQ_PRIO;
        playConfig->FlagCallback = PLAY_NULL_PTR;

        for( uint32_t elementIdx = 0u; PLAY_ELEMENT_CNT > elementIdx; elementIdx++ )
        {
            playConfig->Element[ elementIdx ].Lut         = 0u;
            playConfig->Element[ elementIdx ].ClockEnable = PLAY_CE_ALWAYS;

            for( uint32_t inputIdx = 0u; PLAY_ELEMENT_INPUT_CNT > inputIdx; inputIdx++ )
            {
                playConfig->Element[ elementIdx ].Input[ inputIdx ] = PLAY_SRC_ZERO;
            }
        }

        for( uint32_t inputIdx = 0u; PLAY_INPUT_CNT > inputIdx; inputIdx++ )
        {
            playConfig->Input[ inputIdx ].Premux      = PLAY_PREMUX_PIN;
            playConfig->Input[ inputIdx ].FilterWidth = 0u;
            playConfig->Input[ inputIdx ].EdgeDetect  = PLAY_EDGE_DETECT_NONE;
        }

        for( uint32_t outputIdx = 0u; PLAY_OUTPUT_CNT > outputIdx; outputIdx++ )
        {
            playConfig->Output[ outputIdx ] = (play_OutputSource_t)outputIdx;
        }

        for( uint32_t flagIdx = 0u; PLAY_FLAG_ID_CNT > flagIdx; flagIdx++ )
        {
            playConfig->Flag[ flagIdx ].Edge      = PLAY_FLAG_EDGE_RISING;
            playConfig->Flag[ flagIdx ].IrqEnable = PLAY_FUNCTION_INACTIVE;
        }

        retState = PLAY_REQUEST_OK;
    }
    else
    {
        /* No output pointer, nothing is written */
        retState = PLAY_REQUEST_ERROR;
    }
#else
    (void)playConfig;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Loads the whole logic and starts the array.
 *
 * The configuration is checked first (a reference to a signal the element cannot see rejects it before the
 * first register is written), then the array is stopped, the filters, the elements, the outputs and the flags
 * are written (every register is read back) and the array is started. On a failure while writing the array
 * stays stopped.
 *
 * \param playConfig [in]: Pointer to the configuration (the clock, priority and callback are used by \ref Play_Init)
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid configuration, a not initialized or locked
 *         module, or a register that does not hold the value
 */
play_RequestState_t Play_Set_Config( const play_Config_t * const playConfig )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( ( PLAY_FUNCTION_ACTIVE   == play_Runtime.InitState ) &&
        ( PLAY_FUNCTION_INACTIVE == play_Runtime.LockState )    )
    {
        retState = Play_Check_Config( playConfig );
    }
    else
    {
        /* Module is not initialized or the configuration is locked */
        retState = PLAY_REQUEST_ERROR;
    }

    if( PLAY_REQUEST_OK == retState )
    {
        retState = Play_Reg_Set_Unlock( PLAY_FUNCTION_ACTIVE );
    }
    else
    {
        /* Configuration was rejected, no register is written */
    }

    if( PLAY_REQUEST_OK == retState )
    {
        play_Runtime.State = PLAY_STATE_INACTIVE;
        retState           = Play_Write_Config( playConfig );
    }
    else
    {
        /* Previous step failed, no action required */
    }

    if( PLAY_REQUEST_OK == retState )
    {
        retState = Play_Reg_Set_Unlock( PLAY_FUNCTION_INACTIVE );
    }
    else
    {
        /* Previous step failed, the array stays stopped */
    }

    if( PLAY_REQUEST_OK == retState )
    {
        play_Runtime.State = PLAY_STATE_ACTIVE;
    }
    else
    {
        /* Previous step failed, no action required */
    }
#else
    (void)playConfig;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Loads one logic element (only while the array is stopped, the configuration registers are write
 *        protected while it runs).
 *
 * \param elementId [in]: Logic element
 * \param element   [in]: Truth table, input sources and clock enable of the element
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid element or reference, a not initialized,
 *         locked or running module
 */
play_RequestState_t Play_Set_Element( play_ElementId_t elementId, const play_Element_t * const element )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( ( PLAY_FUNCTION_ACTIVE   == play_Runtime.InitState ) &&
        ( PLAY_FUNCTION_INACTIVE == play_Runtime.LockState ) &&
        ( PLAY_STATE_INACTIVE    == play_Runtime.State     )    )
    {
        play_RegElement_t regElement = { 0 };

        retState = Play_Check_Element( elementId, element, &regElement );

        if( PLAY_REQUEST_OK == retState )
        {
            retState = Play_Reg_Set_Element( elementId, &regElement );
        }
        else
        {
            /* Element was rejected, no register is written */
        }
    }
    else
    {
        /* Module is not initialized, locked or the array runs */
        retState = PLAY_REQUEST_ERROR;
    }
#else
    (void)elementId;
    (void)element;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Reads one logic element back from the registers.
 *
 * An input that reads logic 0 on the element is returned as \ref PLAY_SRC_ZERO, a reserved clock enable code
 * as \ref PLAY_CE_DISABLED (the hardware reads reserved codes as 0).
 *
 * \param elementId [in] : Logic element
 * \param element   [out]: Truth table, input sources and clock enable of the element
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid element, a PLAY_NULL_PTR pointer or a not
 *         initialized module
 */
play_RequestState_t Play_Get_Element( play_ElementId_t elementId, play_Element_t * const element )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    play_RegElement_t regElement = { 0 };

    if( ( PLAY_FUNCTION_ACTIVE == play_Runtime.InitState ) &&
        ( PLAY_NULL_PTR        != element                )    )
    {
        retState = Play_Reg_Get_Element( elementId, &regElement );
    }
    else
    {
        /* Module is not initialized or no output pointer */
        retState = PLAY_REQUEST_ERROR;
    }

    if( PLAY_REQUEST_OK == retState )
    {
        element->Lut = regElement.Lut;

        for( uint32_t inputIdx = 0u; PLAY_ELEMENT_INPUT_CNT > inputIdx; inputIdx++ )
        {
            const uint32_t inputCode = regElement.InputCode[ inputIdx ];

            element->Input[ inputIdx ] = (play_Source_t)inputCode;

            if( PLAY_SRC_CODE_DIRECT_CNT > inputCode )
            {
                const uint32_t visible = ( (uint32_t)play_DirectVisible[ elementId ] >> inputCode );

                if( PLAY_BITS_CLEAR == ( visible & PLAY_BIT_ONE ) )
                {
                    element->Input[ inputIdx ] = PLAY_SRC_ZERO;
                }
                else
                {
                    /* The direct output is visible, the code is the source */
                }
            }
            else
            {
                /* Registered output, array input or software input, the code is the source */
            }
        }

        if( ( PLAY_CE_LAST_FIXED_CODE < regElement.ClockCode ) &&
            ( PLAY_CE_REGISTERED_0    > regElement.ClockCode )    )
        {
            element->ClockEnable = PLAY_CE_DISABLED;
        }
        else
        {
            element->ClockEnable = (play_ClockEnable_t)regElement.ClockCode;
        }
    }
    else
    {
        /* Previous step failed, no action required */
    }
#else
    (void)elementId;
    (void)element;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Configures the pre-multiplexer, the filter and the edge detection of one array input (only while the
 *        array is stopped).
 *
 * \param inputId [in]: Array input
 * \param input   [in]: Conditioning of the input
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid input or value, a not initialized,
 *         locked or running module
 */
play_RequestState_t Play_Set_InputConditioning( play_InputId_t inputId, const play_Input_t * const input )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( ( PLAY_FUNCTION_ACTIVE   == play_Runtime.InitState ) &&
        ( PLAY_FUNCTION_INACTIVE == play_Runtime.LockState ) &&
        ( PLAY_STATE_INACTIVE    == play_Runtime.State     )    )
    {
        retState = Play_Reg_Set_Input( inputId, input );
    }
    else
    {
        /* Module is not initialized, locked or the array runs */
        retState = PLAY_REQUEST_ERROR;
    }
#else
    (void)inputId;
    (void)input;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Locks the configuration until the next reset (the array must run).
 *
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR when the module is not initialized or the array does not run
 */
play_RequestState_t Play_Set_Lock( void )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( ( PLAY_FUNCTION_ACTIVE == play_Runtime.InitState ) &&
        ( PLAY_STATE_ACTIVE    == play_Runtime.State     )    )
    {
        play_Runtime.LockState = PLAY_FUNCTION_ACTIVE;
        retState               = PLAY_REQUEST_OK;
    }
    else
    {
        /* Module is not initialized or the array does not run */
        retState = PLAY_REQUEST_ERROR;
    }
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Reads the state of the lock.
 *
 * \param lockState [out]: \ref PLAY_FUNCTION_ACTIVE when the configuration is locked
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for a PLAY_NULL_PTR pointer or a not initialized module
 */
play_RequestState_t Play_Get_LockState( play_FunctionState_t * const lockState )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( ( PLAY_FUNCTION_ACTIVE == play_Runtime.InitState ) &&
        ( PLAY_NULL_PTR        != lockState              )    )
    {
        *lockState = play_Runtime.LockState;
        retState   = PLAY_REQUEST_OK;
    }
    else
    {
        /* Module is not initialized or no output pointer */
        retState = PLAY_REQUEST_ERROR;
    }
#else
    (void)lockState;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Starts the array: the configuration becomes write protected and the registers of the elements run.
 *
 * \return \ref PLAY_REQUEST_OK (also when the array already runs), \ref PLAY_REQUEST_ERROR when the module is not
 *         initialized or the bit did not take the value
 */
play_RequestState_t Play_Set_Active( void )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( PLAY_FUNCTION_ACTIVE == play_Runtime.InitState )
    {
        retState = Play_Reg_Set_Unlock( PLAY_FUNCTION_INACTIVE );
    }
    else
    {
        /* Module is not initialized */
        retState = PLAY_REQUEST_ERROR;
    }

    if( PLAY_REQUEST_OK == retState )
    {
        play_Runtime.State = PLAY_STATE_ACTIVE;
    }
    else
    {
        /* Previous step failed, no action required */
    }
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Stops the array: the configuration is writable and the registers of the elements are held in reset.
 *
 * \return \ref PLAY_REQUEST_OK (also when the array is stopped), \ref PLAY_REQUEST_ERROR when the module is not
 *         initialized, is locked or the bit did not take the value
 */
play_RequestState_t Play_Set_Inactive( void )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( ( PLAY_FUNCTION_ACTIVE   == play_Runtime.InitState ) &&
        ( PLAY_FUNCTION_INACTIVE == play_Runtime.LockState )    )
    {
        retState = Play_Reg_Set_Unlock( PLAY_FUNCTION_ACTIVE );
    }
    else
    {
        /* Module is not initialized or the configuration is locked */
        retState = PLAY_REQUEST_ERROR;
    }

    if( PLAY_REQUEST_OK == retState )
    {
        play_Runtime.State = PLAY_STATE_INACTIVE;
    }
    else
    {
        /* Previous step failed, no action required */
    }
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Reads the state of the module.
 *
 * \param playState [out]: Module state
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for a PLAY_NULL_PTR pointer
 */
play_RequestState_t Play_Get_State( play_State_t * const playState )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( PLAY_NULL_PTR != playState )
    {
        *playState = play_Runtime.State;
        retState   = PLAY_REQUEST_OK;
    }
    else
    {
        /* No output pointer, nothing is written */
        retState = PLAY_REQUEST_ERROR;
    }
#else
    (void)playState;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Sets or clears a software input (atomic, works while the array runs).
 *
 * \param inputId [in]: Software input
 * \param level   [in]: Requested level
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid input or level, a not initialized module,
 *         or when a previous write is not completed (play clock stopped)
 */
play_RequestState_t Play_Set_SoftwareInput( play_SoftwareInput_t inputId, play_Level_t level )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( ( PLAY_FUNCTION_ACTIVE == play_Runtime.InitState ) &&
        ( PLAY_LEVEL_HIGH      >= level                  )    )
    {
        retState = Play_Reg_Set_SoftwareInput( inputId, level );
    }
    else
    {
        /* Module is not initialized or invalid level */
        retState = PLAY_REQUEST_ERROR;
    }
#else
    (void)inputId;
    (void)level;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Reads the level of an array output (the raw level of the logic element output it is connected to,
 *        read from the output status register, RM 24.3.10: the value can change asynchronously).
 *
 * \param outputId [in] : Array output
 * \param level    [out]: Level of the output
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid output, a PLAY_NULL_PTR pointer or a not
 *         initialized module
 */
play_RequestState_t Play_Get_Output( play_OutputId_t outputId, play_Level_t * const level )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    uint32_t outputSelect = PLAY_BITS_CLEAR;

    if( ( PLAY_FUNCTION_ACTIVE == play_Runtime.InitState ) &&
        ( PLAY_NULL_PTR        != level                  )    )
    {
        retState = Play_Get_BankVal( PLAY_BANK_OUTCFG, (uint32_t)outputId, &outputSelect );
    }
    else
    {
        /* Module is not initialized or no output pointer */
        retState = PLAY_REQUEST_ERROR;
    }

    if( PLAY_REQUEST_OK == retState )
    {
        const uint32_t outputStatus = Play_Get_RegVal( PLAY_REG_OSR, UINT32_MAX );

        if( PLAY_BITS_CLEAR != ( ( outputStatus >> ( outputSelect & PLAY_OUTxCFG_SEL_Msk ) ) & PLAY_BIT_ONE ) )
        {
            *level = PLAY_LEVEL_HIGH;
        }
        else
        {
            *level = PLAY_LEVEL_LOW;
        }
    }
    else
    {
        /* Previous step failed, no action required */
    }
#else
    (void)outputId;
    (void)level;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Reads a flag (set by the transition of an element output, cleared by \ref Play_Set_FlagClear).
 *
 * \param flagId    [in] : Flag
 * \param flagState [out]: State of the flag
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid flag, a PLAY_NULL_PTR pointer or a not
 *         initialized module
 */
play_RequestState_t Play_Get_Flag( play_FlagId_t flagId, play_FlagState_t * const flagState )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( ( PLAY_FUNCTION_ACTIVE == play_Runtime.InitState ) &&
        ( PLAY_FLAG_ID_CNT     >  flagId                 ) &&
        ( PLAY_NULL_PTR        != flagState              )    )
    {
        const uint32_t flagBit = Play_Get_RegBit( PLAY_REG_FLSTAT, ( PLAY_BIT_ONE << (uint32_t)flagId ) );

        if( PLAY_BITS_CLEAR != flagBit )
        {
            *flagState = PLAY_FLAG_ACTIVE;
        }
        else
        {
            *flagState = PLAY_FLAG_INACTIVE;
        }

        retState = PLAY_REQUEST_OK;
    }
    else
    {
        /* Module is not initialized, invalid flag or no output pointer */
        retState = PLAY_REQUEST_ERROR;
    }
#else
    (void)flagId;
    (void)flagState;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Clears a flag.
 *
 * \param flagId [in]: Flag
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid flag or a not initialized module
 */
play_RequestState_t Play_Set_FlagClear( play_FlagId_t flagId )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( ( PLAY_FUNCTION_ACTIVE == play_Runtime.InitState ) &&
        ( PLAY_FLAG_ID_CNT     >  flagId                 )    )
    {
        Play_Set_RegRaw( PLAY_REG_FLCLR, ( PLAY_BIT_ONE << (uint32_t)flagId ) );
        retState = PLAY_REQUEST_OK;
    }
    else
    {
        /* Module is not initialized or invalid flag */
        retState = PLAY_REQUEST_ERROR;
    }
#else
    (void)flagId;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Sets the NVIC priority of the PLAY interrupt line.
 *
 * \param irqPriority [in]: Requested priority
 * \return \ref PLAY_REQUEST_OK, or \ref PLAY_REQUEST_ERROR when the NVIC rejected it
 */
play_RequestState_t Play_Set_IrqPriority( play_IrqPrio_t irqPriority )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    const nvic_RequestState_t nvicState = Nvic_Set_PeriphIrq_Prio( NVIC_PERIPH_IRQ_PLAY1, (nvic_IrqPrio_t)irqPriority );

    if( NVIC_REQUEST_OK == nvicState )
    {
        retState = PLAY_REQUEST_OK;
    }
    else
    {
        retState = PLAY_REQUEST_ERROR;
    }
#else
    (void)irqPriority;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Reads the NVIC priority of the PLAY interrupt line.
 *
 * \param irqPriority [out]: Pointer to the priority (not changed on error)
 * \return \ref PLAY_REQUEST_OK, or \ref PLAY_REQUEST_ERROR for a PLAY_NULL_PTR pointer or when the NVIC rejected the
 *         read
 */
play_RequestState_t Play_Get_IrqPriority( play_IrqPrio_t * const irqPriority )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( PLAY_NULL_PTR != irqPriority )
    {
        nvic_IrqPrio_t            nvicPrio  = 0u;
        const nvic_RequestState_t nvicState = Nvic_Get_PeriphIrq_Prio( NVIC_PERIPH_IRQ_PLAY1, &nvicPrio );

        if( NVIC_REQUEST_OK == nvicState )
        {
            *irqPriority = (play_IrqPrio_t)nvicPrio;
            retState     = PLAY_REQUEST_OK;
        }
        else
        {
            retState = PLAY_REQUEST_ERROR;
        }
    }
    else
    {
        /* No output pointer, nothing is written */
        retState = PLAY_REQUEST_ERROR;
    }
#else
    (void)irqPriority;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Configures a pin as an array input (alternate function PLAY, no pull).
 *
 * \param inputPin [in]: Pin from \ref play_InputPin_t
 * \return \ref PLAY_REQUEST_OK, or \ref PLAY_REQUEST_ERROR for \ref PLAY_IN_PIN_UNUSED or when the Gpio module
 *         rejects the configuration
 */
play_RequestState_t Play_InitInputGpio( play_InputPin_t inputPin )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( PLAY_IN_PIN_UNUSED != inputPin )
    {
        gpio_Config_t       gpioConfig;
        gpio_RequestState_t gpioState = GPIO_REQUEST_ERROR;

        gpioConfig.PortId         = (gpio_PortId_t)PLAY_BIT_MASK_DECODE_PORT( inputPin );
        gpioConfig.PinId          = (gpio_PinId_t)PLAY_BIT_MASK_DECODE_PIN( inputPin );
        gpioConfig.PinMode        = GPIO_PIN_MODE_ALTERNATE;
        gpioConfig.PinPull        = GPIO_PIN_PULL_NONE;
        gpioConfig.PinSpeed       = GPIO_PIN_SPEED_VERY_HIGH;
        gpioConfig.PinOutType     = GPIO_PIN_OUTPUT_PUSHPULL;
        gpioConfig.PinAltFunction = (gpio_AltFunction_t)PLAY_BIT_MASK_DECODE_AF( inputPin );
        gpioConfig.PinActiveLevel = GPIO_PIN_LEVEL_HIGH;
        gpioState                 = Gpio_Init( &gpioConfig );

        if( GPIO_REQUEST_OK == gpioState )
        {
            retState = PLAY_REQUEST_OK;
        }
        else
        {
            /* Gpio rejected the configuration */
            retState = PLAY_REQUEST_ERROR;
        }
    }
    else
    {
        /* No pin assigned */
        retState = PLAY_REQUEST_ERROR;
    }
#else
    (void)inputPin;
#endif /* PLAY1 */

    return ( retState );
}


/**
 * \brief Configures a pin as an array output (alternate function PLAY, push-pull).
 *
 * \param outputPin [in]: Pin from \ref play_OutputPin_t
 * \return \ref PLAY_REQUEST_OK, or \ref PLAY_REQUEST_ERROR for \ref PLAY_OUT_PIN_UNUSED or when the Gpio module
 *         rejects the configuration
 */
play_RequestState_t Play_InitOutputGpio( play_OutputPin_t outputPin )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

#if defined(PLAY1)
    if( PLAY_OUT_PIN_UNUSED != outputPin )
    {
        gpio_Config_t       gpioConfig;
        gpio_RequestState_t gpioState = GPIO_REQUEST_ERROR;

        gpioConfig.PortId         = (gpio_PortId_t)PLAY_BIT_MASK_DECODE_PORT( outputPin );
        gpioConfig.PinId          = (gpio_PinId_t)PLAY_BIT_MASK_DECODE_PIN( outputPin );
        gpioConfig.PinMode        = GPIO_PIN_MODE_ALTERNATE;
        gpioConfig.PinPull        = GPIO_PIN_PULL_NONE;
        gpioConfig.PinSpeed       = GPIO_PIN_SPEED_VERY_HIGH;
        gpioConfig.PinOutType     = GPIO_PIN_OUTPUT_PUSHPULL;
        gpioConfig.PinAltFunction = (gpio_AltFunction_t)PLAY_BIT_MASK_DECODE_AF( outputPin );
        gpioConfig.PinActiveLevel = GPIO_PIN_LEVEL_HIGH;
        gpioState                 = Gpio_Init( &gpioConfig );

        if( GPIO_REQUEST_OK == gpioState )
        {
            retState = PLAY_REQUEST_OK;
        }
        else
        {
            /* Gpio rejected the configuration */
            retState = PLAY_REQUEST_ERROR;
        }
    }
    else
    {
        /* No pin assigned */
        retState = PLAY_REQUEST_ERROR;
    }
#else
    (void)outputPin;
#endif /* PLAY1 */

    return ( retState );
}

#if defined(PLAY1)
/* ========================== LOCAL FUNCTIONS =============================== */

/**
 * \brief Converts the selection of an element input to its hardware code.
 *
 * The direct output of an element is accepted only when the element can see it (\ref play_DirectVisible),
 * \ref PLAY_SRC_ZERO is converted to a code that reads 0 on the element.
 *
 * \param elementId [in] : Element the input belongs to
 * \param source    [in] : Source of the input
 * \param code      [out]: Hardware selection code
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid source or one the element cannot see
 */
static play_RequestState_t Play_Get_SourceCode( play_ElementId_t elementId,
                                                play_Source_t source,
                                                uint32_t * const code )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

    if( PLAY_SRC_CODE_DIRECT_CNT > source )
    {
        const uint32_t visible = ( (uint32_t)play_DirectVisible[ elementId ] >> (uint32_t)source );

        if( PLAY_BITS_CLEAR != ( visible & PLAY_BIT_ONE ) )
        {
            *code    = (uint32_t)source;
            retState = PLAY_REQUEST_OK;
        }
        else
        {
            /* The element cannot see this direct output */
            retState = PLAY_REQUEST_ERROR;
        }
    }
    else if( PLAY_SRC_ZERO > source )
    {
        *code    = (uint32_t)source;
        retState = PLAY_REQUEST_OK;
    }
    else if( PLAY_SRC_ZERO == source )
    {
        if( PLAY_ELEMENT_15 == elementId )
        {
            *code = PLAY_SRC_CODE_ZERO_ELEMENT_15;
        }
        else
        {
            *code = PLAY_SRC_CODE_ZERO;
        }

        retState = PLAY_REQUEST_OK;
    }
    else
    {
        /* Not a source of the list */
        retState = PLAY_REQUEST_ERROR;
    }

    return ( retState );
}


/**
 * \brief Converts the clock enable of an element register to its hardware code.
 *
 * \param elementId   [in] : Element the register belongs to
 * \param clockEnable [in] : Clock enable selection
 * \param code        [out]: Hardware selection code
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for a reserved code or the registered output of the
 *         element itself
 */
static play_RequestState_t Play_Get_ClockCode( play_ElementId_t elementId,
                                               play_ClockEnable_t clockEnable,
                                               uint32_t * const code )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

    if( PLAY_CE_LAST_FIXED_CODE >= clockEnable )
    {
        *code    = (uint32_t)clockEnable;
        retState = PLAY_REQUEST_OK;
    }
    else if( ( PLAY_CE_REGISTERED_0 <= clockEnable ) &&
             ( PLAY_CE_CNT          >  clockEnable )    )
    {
        const uint32_t ownCode = ( (uint32_t)PLAY_CE_REGISTERED_0 + (uint32_t)elementId );

        if( ownCode != (uint32_t)clockEnable )
        {
            *code    = (uint32_t)clockEnable;
            retState = PLAY_REQUEST_OK;
        }
        else
        {
            /* The register cannot be clocked by its own output */
            retState = PLAY_REQUEST_ERROR;
        }
    }
    else
    {
        /* Reserved code */
        retState = PLAY_REQUEST_ERROR;
    }

    return ( retState );
}


/**
 * \brief Checks a logic element and converts it to the hardware codes.
 *
 * \param elementId  [in] : Logic element
 * \param element    [in] : Element to check
 * \param regElement [out]: Truth table and the hardware codes
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid element or reference
 */
static play_RequestState_t Play_Check_Element( play_ElementId_t elementId,
                                               const play_Element_t * const element,
                                               play_RegElement_t * const regElement )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

    if( ( PLAY_ELEMENT_CNT >  elementId  ) &&
        ( PLAY_NULL_PTR    != element    ) &&
        ( PLAY_NULL_PTR    != regElement )    )
    {
        retState = Play_Get_ClockCode( elementId, element->ClockEnable, &regElement->ClockCode );
        regElement->Lut = element->Lut;

        for( uint32_t inputIdx = 0u; PLAY_ELEMENT_INPUT_CNT > inputIdx; inputIdx++ )
        {
            if( PLAY_REQUEST_OK == retState )
            {
                retState = Play_Get_SourceCode( elementId,
                                                element->Input[ inputIdx ],
                                                &regElement->InputCode[ inputIdx ] );
            }
            else
            {
                /* Previous reference was rejected, no action required */
            }
        }
    }
    else
    {
        /* Invalid element or PLAY_NULL_PTR pointer */
        retState = PLAY_REQUEST_ERROR;
    }

    return ( retState );
}


/**
 * \brief Checks the whole configuration (no register is written).
 *
 * \param playConfig [in]: Configuration to check
 * \return \ref PLAY_REQUEST_OK when every element, input, output and flag of the configuration is valid
 */
static play_RequestState_t Play_Check_Config( const play_Config_t * const playConfig )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

    if( PLAY_NULL_PTR != playConfig )
    {
        retState = PLAY_REQUEST_OK;

        for( uint32_t elementIdx = 0u; PLAY_ELEMENT_CNT > elementIdx; elementIdx++ )
        {
            play_RegElement_t regElement = { 0 };

            if( PLAY_REQUEST_OK == retState )
            {
                retState = Play_Check_Element( (play_ElementId_t)elementIdx,
                                               &playConfig->Element[ elementIdx ],
                                               &regElement );
            }
            else
            {
                /* Previous element was rejected, no action required */
            }
        }

        for( uint32_t inputIdx = 0u; PLAY_INPUT_CNT > inputIdx; inputIdx++ )
        {
            const uint32_t premuxInput = PLAY_PREMUX_DECODE_INPUT( playConfig->Input[ inputIdx ].Premux );

            if( ( PLAY_PREMUX_CNT      <= playConfig->Input[ inputIdx ].Premux      ) ||
                ( PLAY_EDGE_DETECT_CNT <= playConfig->Input[ inputIdx ].EdgeDetect  ) ||
                ( ( PLAY_PREMUX_PIN    != playConfig->Input[ inputIdx ].Premux ) &&
                  ( inputIdx           != premuxInput                          )    )    )
            {
                retState = PLAY_REQUEST_ERROR;
            }
            else
            {
                /* Input is valid */
            }
        }

        for( uint32_t outputIdx = 0u; PLAY_OUTPUT_CNT > outputIdx; outputIdx++ )
        {
            if( PLAY_OUT_SRC_CNT <= playConfig->Output[ outputIdx ] )
            {
                retState = PLAY_REQUEST_ERROR;
            }
            else
            {
                /* Output source is valid */
            }
        }

        for( uint32_t flagIdx = 0u; PLAY_FLAG_ID_CNT > flagIdx; flagIdx++ )
        {
            if( ( PLAY_FLAG_EDGE_CNT   <= playConfig->Flag[ flagIdx ].Edge      ) ||
                ( PLAY_FUNCTION_ACTIVE <  playConfig->Flag[ flagIdx ].IrqEnable )    )
            {
                retState = PLAY_REQUEST_ERROR;
            }
            else
            {
                /* Flag is valid */
            }
        }
    }
    else
    {
        /* PLAY_NULL_PTR pointer */
        retState = PLAY_REQUEST_ERROR;
    }

    return ( retState );
}


/**
 * \brief Writes the filters, the elements, the outputs and the flags of a checked configuration (the array is stopped).
 *
 * \param playConfig [in]: Checked configuration
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR at the first register that does not hold the value
 */
static play_RequestState_t Play_Write_Config( const play_Config_t * const playConfig )
{
    play_RequestState_t retState = PLAY_REQUEST_OK;

    for( uint32_t inputIdx = 0u; PLAY_INPUT_CNT > inputIdx; inputIdx++ )
    {
        if( PLAY_REQUEST_OK == retState )
        {
            retState = Play_Reg_Set_Input( (play_InputId_t)inputIdx, &playConfig->Input[ inputIdx ] );
        }
        else
        {
            /* Previous input failed, no action required */
        }
    }

    for( uint32_t elementIdx = 0u; PLAY_ELEMENT_CNT > elementIdx; elementIdx++ )
    {
        play_RegElement_t regElement = { 0 };

        if( PLAY_REQUEST_OK == retState )
        {
            retState = Play_Check_Element( (play_ElementId_t)elementIdx,
                                           &playConfig->Element[ elementIdx ],
                                           &regElement );
        }
        else
        {
            /* Previous element failed, no action required */
        }

        if( PLAY_REQUEST_OK == retState )
        {
            retState = Play_Reg_Set_Element( (play_ElementId_t)elementIdx, &regElement );
        }
        else
        {
            /* Element was rejected or a previous one failed, no register is written */
        }
    }

    for( uint32_t outputIdx = 0u; PLAY_OUTPUT_CNT > outputIdx; outputIdx++ )
    {
        if( PLAY_REQUEST_OK == retState )
        {
            retState = Play_Set_BankVal( PLAY_BANK_OUTCFG, outputIdx, (uint32_t)playConfig->Output[ outputIdx ] );
        }
        else
        {
            /* Previous output failed, no action required */
        }
    }

    if( PLAY_REQUEST_OK == retState )
    {
        retState = Play_Write_Flags( playConfig );
    }
    else
    {
        /* Previous step failed, no action required */
    }

    return ( retState );
}


/**
 * \brief Writes the flag edges and the flag interrupt enables (stale flags are cleared first).
 *
 * \param playConfig [in]: Checked configuration
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR when a register does not hold the value
 */
static play_RequestState_t Play_Write_Flags( const play_Config_t * const playConfig )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;
    uint32_t            edgeMask = PLAY_BITS_CLEAR;
    uint32_t            irqMask  = PLAY_BITS_CLEAR;
    uint32_t            readBack = PLAY_BITS_CLEAR;

    for( uint32_t flagIdx = 0u; PLAY_FLAG_ID_CNT > flagIdx; flagIdx++ )
    {
        if( PLAY_FLAG_EDGE_RISING == playConfig->Flag[ flagIdx ].Edge )
        {
            edgeMask |= ( PLAY_BIT_ONE << flagIdx );
        }
        else
        {
            /* Falling edge, the bit stays clear */
        }

        if( PLAY_FUNCTION_ACTIVE == playConfig->Flag[ flagIdx ].IrqEnable )
        {
            irqMask |= ( PLAY_BIT_ONE << flagIdx );
        }
        else
        {
            /* Interrupt disabled, the bit stays clear */
        }
    }

    Play_Set_RegVal( PLAY_REG_FLIER, UINT32_MAX, PLAY_BITS_CLEAR );
    retState = Play_Reg_Set_FlagCtl( edgeMask );

    if( PLAY_REQUEST_OK == retState )
    {
        Play_Set_RegRaw( PLAY_REG_FLCLR, UINT32_MAX );
        Play_Set_RegVal( PLAY_REG_FLIER, UINT32_MAX, irqMask );
        readBack = Play_Get_RegVal( PLAY_REG_FLIER, UINT32_MAX );

        if( irqMask == readBack )
        {
            retState = PLAY_REQUEST_OK;
        }
        else
        {
            /* Interrupt enable register does not hold the value */
            retState = PLAY_REQUEST_ERROR;
        }
    }
    else
    {
        /* Edge control was not written, no action required */
    }

    return ( retState );
}


/**
 * \brief Installs the handler of the PLAY interrupt, sets its priority and enables the NVIC line.
 *
 * \param irqPriority [in]: Interrupt priority
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR when the NVIC rejects a step
 */
static play_RequestState_t Play_Set_ModuleIrq( play_IrqPrio_t irqPriority )
{
    play_RequestState_t retState  = PLAY_REQUEST_ERROR;
    nvic_RequestState_t nvicState = Nvic_Set_PeriphIrq_Handler( NVIC_PERIPH_IRQ_PLAY1, Play_IsrHandler );

    if( NVIC_REQUEST_OK == nvicState )
    {
        nvicState = Nvic_Set_PeriphIrq_Prio( NVIC_PERIPH_IRQ_PLAY1, (nvic_IrqPrio_t)irqPriority );
    }
    else
    {
        /* Handler configuration failed */
    }

    if( NVIC_REQUEST_OK == nvicState )
    {
        nvicState = Nvic_Set_PeriphIrq_Active( NVIC_PERIPH_IRQ_PLAY1 );
    }
    else
    {
        /* Priority configuration failed */
    }

    if( NVIC_REQUEST_OK == nvicState )
    {
        retState = PLAY_REQUEST_OK;
    }
    else
    {
        retState = PLAY_REQUEST_ERROR;
    }

    return ( retState );
}


/**
 * \brief Releases what \ref Play_Init acquired: the flag interrupts, the NVIC line, the clock and the runtime data.
 */
static void Play_Release( void )
{
    Play_Set_RegVal( PLAY_REG_FLIER, UINT32_MAX, PLAY_BITS_CLEAR );
    (void)Nvic_Set_PeriphIrq_Inactive( NVIC_PERIPH_IRQ_PLAY1 );
    (void)Play_Reg_Set_Unlock( PLAY_FUNCTION_ACTIVE );
    (void)Rcc_Set_PeriphInactive( play_Runtime.ClkId );

    play_Runtime.InitState    = PLAY_FUNCTION_INACTIVE;
    play_Runtime.State        = PLAY_STATE_UNINIT;
    play_Runtime.LockState    = PLAY_FUNCTION_INACTIVE;
    play_Runtime.ClkId        = RCC_PERIPH_ID_CNT;
    play_Runtime.FlagCallback = PLAY_NULL_PTR;
}

/* =========================== INTERRUPT HANDLERS =========================== */

/**
 * \brief PLAY interrupt handler.
 *
 * Every flag that is set and enabled is cleared first (so a transition during the callback sets it again)
 * and reported to the callback.
 */
static void Play_IsrHandler( void )
{
    const uint32_t flagStatus = Play_Get_RegVal( PLAY_REG_FLSTAT, UINT32_MAX );
    const uint32_t flagEnable = Play_Get_RegVal( PLAY_REG_FLIER, UINT32_MAX );
    const uint32_t flagMask   = ( flagStatus & flagEnable );

    for( uint32_t flagIdx = 0u; PLAY_FLAG_ID_CNT > flagIdx; flagIdx++ )
    {
        if( PLAY_BITS_CLEAR != ( flagMask & ( PLAY_BIT_ONE << flagIdx ) ) )
        {
            Play_Set_RegRaw( PLAY_REG_FLCLR, ( PLAY_BIT_ONE << flagIdx ) );

            if( PLAY_NULL_PTR != play_Runtime.FlagCallback )
            {
                play_Runtime.FlagCallback( (play_FlagId_t)flagIdx );
            }
            else
            {
                /* Callback is not configured */
            }
        }
        else
        {
            /* Flag is not set or its interrupt is not enabled */
        }
    }

    __DSB();
}

#endif /* PLAY1 */
