/**
 * \author Mr.Nobody
 * \file Play_Reg.c
 * \ingroup Play
 * \brief Play module Reg component functionality.
 *
 * Register access of the module. The PLAY registers are written only here, the masks come from
 * the CMSIS device header. Properties of the registers, which the protocol respects (RM0517,
 * PLAY chapter, section 24.6):
 * - the configuration registers (filters, logic elements, outputs) ignore writes while
 *   PLAY_CFGCR.UNLOCK = 0, every write of them is therefore read back,
 * - PLAY_FLCTL and the software inputs are in the play clock domain: a write is stored until
 *   the next play clock cycle and another write to the same register is ignored meanwhile,
 *   the busy flags of PLAY_MSR are polled with a bounded loop before and after the write,
 * - PLAY_SWINSET, PLAY_SWINCLR and PLAY_FLCLR act on the written 1 bits only (no read-modify-write).
 *
 */
/* ============================== INCLUDES ================================== */
#include "Play_Reg.h"                       /* Self include                   */
#include "Play_Types.h"                     /* Module types definitions       */
#include "Play.h"                           /* Shared constants               */
#include "Stm32.h"                          /* PLAY registers definition      */
/* ============================== TYPEDEFS ================================== */

#if defined(PLAY1)

/** \brief Structure type used to store physical address of PLAY registers. */
typedef struct
{
    play_RegId_t        RegId;   /**< Peripheral register ID      */
    volatile uint32_t * RegAddr; /**< Peripheral register address */
}   play_RegList_t;

/** \brief Structure type used to store physical address of the first register of a PLAY register bank. */
typedef struct
{
    play_RegBank_t      BankId;   /**< Register bank ID                    */
    volatile uint32_t * BankAddr; /**< Address of the first bank register  */
}   play_BankList_t;

/* ========================== SYMBOLIC CONSTANTS ============================ */

/** \brief Register value without any bit set */
#define PLAY_REG_BITS_CLEAR                 ( 0u )

/** \brief Value of a single bit set in the lowest position */
#define PLAY_REG_BIT_ONE                    ( 1u )

/** \brief Bounded wait of the busy flags of PLAY_MSR (loop iterations, no reference timer) */
#define PLAY_REG_BUSY_TIMEOUT_RAW           ( 0x100000u )

/** \brief Value of a PLAY_LExCFG2 selection field after the shift to the bit 0 (6 bits) */
#define PLAY_REG_SEL_MASK                   ( PLAY_LExCFG2_IN0_SEL_Msk >> PLAY_LExCFG2_IN0_SEL_Pos )

/* =============================== MACROS =================================== */

/* ========================== EXPORTED VARIABLES ============================ */

/* =========================== LOCAL VARIABLES ============================== */

/** \brief PLAY registers configuration structure (reduces code size while referring to the registers) */
static const play_RegList_t play_RegList[] =
{
    { .RegId = PLAY_REG_CFGCR   , .RegAddr = &(PLAY1->CFGCR   ) }, /**< PLAY configuration control register */
    { .RegId = PLAY_REG_SWINSET , .RegAddr = &(PLAY1->SWINSET ) }, /**< PLAY software input set register   */
    { .RegId = PLAY_REG_SWINCLR , .RegAddr = &(PLAY1->SWINCLR ) }, /**< PLAY software input clear register */
    { .RegId = PLAY_REG_OSR     , .RegAddr = &(PLAY1->OSR     ) }, /**< PLAY output status register        */
    { .RegId = PLAY_REG_FLSTAT  , .RegAddr = &(PLAY1->FLSTAT  ) }, /**< PLAY flag status register          */
    { .RegId = PLAY_REG_FLCLR   , .RegAddr = &(PLAY1->FLCLR   ) }, /**< PLAY flag clear register           */
    { .RegId = PLAY_REG_FLIER   , .RegAddr = &(PLAY1->FLIER   ) }, /**< PLAY flag interrupt enable register*/
    { .RegId = PLAY_REG_FLCTL   , .RegAddr = &(PLAY1->FLCTL   ) }, /**< PLAY flag control register         */
    { .RegId = PLAY_REG_MSR     , .RegAddr = &(PLAY1->MSR     ) }, /**< PLAY miscellaneous status register */
};

_Static_assert( (sizeof(play_RegList) / sizeof(play_RegList_t)) == PLAY_REG_CNT,
                "Play_Reg: play_RegList has incorrect size." );

/** \brief PLAY register banks configuration structure */
static const play_BankList_t play_BankList[] =
{
    { .BankId = PLAY_BANK_FILTCFG , .BankAddr = &(PLAY1->FILTCFG[ 0u ]) }, /**< Filter registers    */
    { .BankId = PLAY_BANK_LECFG1  , .BankAddr = &(PLAY1->LECFG1[ 0u ] ) }, /**< Element registers 1 */
    { .BankId = PLAY_BANK_LECFG2  , .BankAddr = &(PLAY1->LECFG2[ 0u ] ) }, /**< Element registers 2 */
    { .BankId = PLAY_BANK_OUTCFG  , .BankAddr = &(PLAY1->OUTCFG[ 0u ] ) }, /**< Output registers    */
};

_Static_assert( (sizeof(play_BankList) / sizeof(play_BankList_t)) == PLAY_BANK_CNT,
                "Play_Reg: play_BankList has incorrect size." );

/** \brief Position of the selection fields of the inputs of a logic element in PLAY_LExCFG2 */
static const uint32_t play_InputSelPos[ PLAY_ELEMENT_INPUT_CNT ] =
{
    PLAY_LExCFG2_IN0_SEL_Pos,
    PLAY_LExCFG2_IN1_SEL_Pos,
    PLAY_LExCFG2_IN2_SEL_Pos,
    PLAY_LExCFG2_IN3_SEL_Pos
};

/* ======================== FORWARD DECLARATIONS ============================ */

static play_RequestState_t Play_Reg_Wait_BusyClear( uint32_t busyMask );

/* ========================= EXPORTED FUNCTIONS ============================= */

/**
 * \brief Sets the register bit with given mask.
 *
 * \param regId   [in]: PLAY register ID
 * \param bitMask [in]: Mask to apply to the register
 */
void Play_Set_RegBit( play_RegId_t regId, uint32_t bitMask )
{
    if( PLAY_REG_CNT > regId )
    {
        *play_RegList[regId].RegAddr |= bitMask;
    }
    else
    {
        /* Invalid register ID, no action required */
    }
}


/**
 * \brief Resets the register bit with given mask.
 *
 * \param regId   [in]: PLAY register ID
 * \param bitMask [in]: Mask to apply to the register
 */
void Play_Reset_RegBit( play_RegId_t regId, uint32_t bitMask )
{
    if( PLAY_REG_CNT > regId )
    {
        *play_RegList[regId].RegAddr &= ~bitMask;
    }
    else
    {
        /* Invalid register ID, no action required */
    }
}


/**
 * \brief Gets the register bit value with given mask.
 *
 * \param regId   [in]: PLAY register ID
 * \param bitMask [in]: Mask to apply to the register
 * \return Register bit value with applied mask, no bit set for invalid register ID
 */
uint32_t Play_Get_RegBit( play_RegId_t regId, uint32_t bitMask )
{
    uint32_t retValue = PLAY_REG_BITS_CLEAR;

    if( PLAY_REG_CNT > regId )
    {
        retValue = ( *play_RegList[regId].RegAddr & bitMask );
    }
    else
    {
        /* Invalid register ID, no bit is set */
        retValue = PLAY_REG_BITS_CLEAR;
    }

    return ( retValue );
}


/**
 * \brief Updates the register value with given mask and value.
 *
 * \param regId    [in]: PLAY register ID
 * \param regMask  [in]: Mask to apply to the register
 * \param regValue [in]: Value to set in the register
 */
void Play_Set_RegVal( play_RegId_t regId, uint32_t regMask, uint32_t regValue )
{
    if( PLAY_REG_CNT > regId )
    {
        *play_RegList[regId].RegAddr = ( ( *play_RegList[regId].RegAddr & ~regMask ) |
                                         ( regValue & regMask ) );
    }
    else
    {
        /* Invalid register ID, no action required */
    }
}


/**
 * \brief Gets the register value with given mask.
 *
 * \param regId   [in]: PLAY register ID
 * \param regMask [in]: Mask to apply to the register
 * \return Register value with applied mask, no bit set for invalid register ID
 */
uint32_t Play_Get_RegVal( play_RegId_t regId, uint32_t regMask )
{
    uint32_t retValue = PLAY_REG_BITS_CLEAR;

    if( PLAY_REG_CNT > regId )
    {
        retValue = ( *play_RegList[regId].RegAddr & regMask );
    }
    else
    {
        /* Invalid register ID, no bit is set */
        retValue = PLAY_REG_BITS_CLEAR;
    }

    return ( retValue );
}


/**
 * \brief Writes the whole register without the read-modify-write (registers that act on the written 1 bits).
 *
 * \param regId    [in]: PLAY register ID
 * \param regValue [in]: Value written to the register
 */
void Play_Set_RegRaw( play_RegId_t regId, uint32_t regValue )
{
    if( PLAY_REG_CNT > regId )
    {
        *play_RegList[regId].RegAddr = regValue;
    }
    else
    {
        /* Invalid register ID, no action required */
    }
}


/**
 * \brief Writes a register of a register bank and reads it back.
 *
 * \param bankId   [in]: Register bank
 * \param regIndex [in]: Index of the register in the bank (element, input or output)
 * \param regValue [in]: Value to write
 * \return \ref PLAY_REQUEST_OK when the register holds the value, \ref PLAY_REQUEST_ERROR for an invalid
 *         bank or index and when the write was ignored (configuration is locked)
 */
play_RequestState_t Play_Set_BankVal( play_RegBank_t bankId, uint32_t regIndex, uint32_t regValue )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

    if( ( PLAY_BANK_CNT     > bankId   ) &&
        ( PLAY_BANK_REG_CNT > regIndex )    )
    {
        volatile uint32_t * const regAddr = &play_BankList[bankId].BankAddr[regIndex];

        *regAddr = regValue;

        if( regValue == *regAddr )
        {
            retState = PLAY_REQUEST_OK;
        }
        else
        {
            /* Write was ignored, the configuration is locked */
            retState = PLAY_REQUEST_ERROR;
        }
    }
    else
    {
        /* Invalid bank or register index */
        retState = PLAY_REQUEST_ERROR;
    }

    return ( retState );
}


/**
 * \brief Reads a register of a register bank.
 *
 * \param bankId   [in] : Register bank
 * \param regIndex [in] : Index of the register in the bank
 * \param regValue [out]: Value of the register
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid bank, index or a PLAY_NULL_PTR pointer
 */
play_RequestState_t Play_Get_BankVal( play_RegBank_t bankId, uint32_t regIndex, uint32_t * const regValue )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

    if( ( PLAY_BANK_CNT     >  bankId   ) &&
        ( PLAY_BANK_REG_CNT >  regIndex ) &&
        ( PLAY_NULL_PTR     != regValue )    )
    {
        *regValue = play_BankList[bankId].BankAddr[regIndex];
        retState  = PLAY_REQUEST_OK;
    }
    else
    {
        /* Invalid bank, register index or output pointer */
        retState = PLAY_REQUEST_ERROR;
    }

    return ( retState );
}


/**
 * \brief Writes PLAY_CFGCR.UNLOCK and reads it back.
 *
 * \param unlockState [in]: \ref PLAY_FUNCTION_ACTIVE unlocks the configuration (the registers of the
 *                          elements are held in reset), \ref PLAY_FUNCTION_INACTIVE locks it and starts the array
 * \return \ref PLAY_REQUEST_OK when the bit holds the requested value, \ref PLAY_REQUEST_ERROR otherwise
 */
play_RequestState_t Play_Reg_Set_Unlock( play_FunctionState_t unlockState )
{
    play_RequestState_t  retState = PLAY_REQUEST_ERROR;
    play_FunctionState_t readBack = PLAY_FUNCTION_INACTIVE;

    if( PLAY_FUNCTION_ACTIVE == unlockState )
    {
        Play_Set_RegBit( PLAY_REG_CFGCR, PLAY_CFGCR_UNLOCK );
    }
    else
    {
        Play_Reset_RegBit( PLAY_REG_CFGCR, PLAY_CFGCR_UNLOCK );
    }

    readBack = Play_Reg_Get_Unlock();

    if( unlockState == readBack )
    {
        retState = PLAY_REQUEST_OK;
    }
    else
    {
        /* Bit did not take the value */
        retState = PLAY_REQUEST_ERROR;
    }

    return ( retState );
}


/**
 * \brief Reads PLAY_CFGCR.UNLOCK.
 *
 * \return \ref PLAY_FUNCTION_ACTIVE when the configuration is unlocked
 */
play_FunctionState_t Play_Reg_Get_Unlock( void )
{
    play_FunctionState_t retState = PLAY_FUNCTION_INACTIVE;
    const uint32_t       unlock   = Play_Get_RegBit( PLAY_REG_CFGCR, PLAY_CFGCR_UNLOCK );

    if( PLAY_REG_BITS_CLEAR != unlock )
    {
        retState = PLAY_FUNCTION_ACTIVE;
    }
    else
    {
        retState = PLAY_FUNCTION_INACTIVE;
    }

    return ( retState );
}


/**
 * \brief Writes the registers of a logic element (the truth table and the selections) with the read-back.
 *
 * \param elementId [in]: Logic element
 * \param element   [in]: Truth table and the hardware selection codes
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid element, a selection code that does not
 *         fit its field, or a write that was ignored
 */
play_RequestState_t Play_Reg_Set_Element( play_ElementId_t elementId, const play_RegElement_t * const element )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

    if( ( PLAY_ELEMENT_CNT  >  elementId          ) &&
        ( PLAY_NULL_PTR     != element            ) &&
        ( PLAY_REG_SEL_MASK >= element->ClockCode )    )
    {
        uint32_t cfg2Value = ( element->ClockCode << PLAY_LExCFG2_CK_SEL_Pos );
        play_RequestState_t codeState = PLAY_REQUEST_OK;

        for( uint32_t inputIdx = 0u; PLAY_ELEMENT_INPUT_CNT > inputIdx; inputIdx++ )
        {
            if( PLAY_REG_SEL_MASK >= element->InputCode[ inputIdx ] )
            {
                cfg2Value |= ( element->InputCode[ inputIdx ] << play_InputSelPos[ inputIdx ] );
            }
            else
            {
                codeState = PLAY_REQUEST_ERROR;
            }
        }

        if( PLAY_REQUEST_OK == codeState )
        {
            retState = Play_Set_BankVal( PLAY_BANK_LECFG1, (uint32_t)elementId, (uint32_t)element->Lut );
        }
        else
        {
            /* Selection code out of its field, nothing is written */
            retState = PLAY_REQUEST_ERROR;
        }

        if( PLAY_REQUEST_OK == retState )
        {
            retState = Play_Set_BankVal( PLAY_BANK_LECFG2, (uint32_t)elementId, cfg2Value );
        }
        else
        {
            /* Previous step failed, no action required */
        }
    }
    else
    {
        /* Invalid element, PLAY_NULL_PTR pointer or clock code out of its field */
        retState = PLAY_REQUEST_ERROR;
    }

    return ( retState );
}


/**
 * \brief Reads the registers of a logic element.
 *
 * \param elementId [in] : Logic element
 * \param element   [out]: Truth table and the hardware selection codes
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid element or a PLAY_NULL_PTR pointer
 */
play_RequestState_t Play_Reg_Get_Element( play_ElementId_t elementId, play_RegElement_t * const element )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;
    uint32_t            cfg1Value = PLAY_REG_BITS_CLEAR;
    uint32_t            cfg2Value = PLAY_REG_BITS_CLEAR;

    if( PLAY_NULL_PTR != element )
    {
        retState = Play_Get_BankVal( PLAY_BANK_LECFG1, (uint32_t)elementId, &cfg1Value );
    }
    else
    {
        /* PLAY_NULL_PTR pointer */
        retState = PLAY_REQUEST_ERROR;
    }

    if( PLAY_REQUEST_OK == retState )
    {
        retState = Play_Get_BankVal( PLAY_BANK_LECFG2, (uint32_t)elementId, &cfg2Value );
    }
    else
    {
        /* Previous step failed, no action required */
    }

    if( PLAY_REQUEST_OK == retState )
    {
        element->Lut       = (play_Lut_t)( cfg1Value & PLAY_LExCFG1_LUT_Msk );
        element->ClockCode = ( ( cfg2Value & PLAY_LExCFG2_CK_SEL_Msk ) >> PLAY_LExCFG2_CK_SEL_Pos );

        for( uint32_t inputIdx = 0u; PLAY_ELEMENT_INPUT_CNT > inputIdx; inputIdx++ )
        {
            element->InputCode[ inputIdx ] = ( ( cfg2Value >> play_InputSelPos[ inputIdx ] ) & PLAY_REG_SEL_MASK );
        }
    }
    else
    {
        /* Register could not be read, no action required */
    }

    return ( retState );
}


/**
 * \brief Writes the filter register of an array input (pre-multiplexer, edge detection and filter) with the read-back.
 *
 * \param inputId [in]: Array input
 * \param input   [in]: Conditioning of the input
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid input, a field out of range, or a write
 *         that was ignored
 */
play_RequestState_t Play_Reg_Set_Input( play_InputId_t inputId, const play_Input_t * const input )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

    if( ( PLAY_INPUT_CNT       >  inputId                                        ) &&
        ( PLAY_NULL_PTR        != input                                          ) &&
        ( PLAY_PREMUX_CNT      >  input->Premux                                  ) &&
        ( PLAY_EDGE_DETECT_CNT >  input->EdgeDetect                              ) &&
        ( ( PLAY_PREMUX_PIN    == input->Premux                             ) ||
          ( (uint32_t)inputId  == PLAY_PREMUX_DECODE_INPUT( input->Premux ) )    )    )
    {
        const uint32_t filtValue = ( ( PLAY_PREMUX_DECODE_SEL( input->Premux ) << PLAY_FILTxCFG_PREMUXSEL_Pos ) |
                                     ( (uint32_t)input->EdgeDetect             << PLAY_FILTxCFG_EDGEDET_Pos   ) |
                                     ( (uint32_t)input->FilterWidth            << PLAY_FILTxCFG_WIDTH_Pos     )   );

        retState = Play_Set_BankVal( PLAY_BANK_FILTCFG, (uint32_t)inputId, filtValue );
    }
    else
    {
        /* Invalid input, PLAY_NULL_PTR pointer or a field out of range */
        retState = PLAY_REQUEST_ERROR;
    }

    return ( retState );
}


/**
 * \brief Writes PLAY_FLCTL (edge direction of the flags) and reads it back after the write completes.
 *
 * \param flagEdgeMask [in]: Bit n set = flag n is set by a rising edge, clear = by a falling edge
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR when a previous write does not complete in time
 *         or the register does not hold the value
 */
play_RequestState_t Play_Reg_Set_FlagCtl( uint32_t flagEdgeMask )
{
    play_RequestState_t retState = Play_Reg_Wait_BusyClear( PLAY_MSR_FLCTLWBFS );

    if( PLAY_REQUEST_OK == retState )
    {
        Play_Set_RegRaw( PLAY_REG_FLCTL, flagEdgeMask );
        retState = Play_Reg_Wait_BusyClear( PLAY_MSR_FLCTLWBFS );
    }
    else
    {
        /* Previous write is still pending, nothing is written */
    }

    if( PLAY_REQUEST_OK == retState )
    {
        const uint32_t readBack = Play_Get_RegVal( PLAY_REG_FLCTL, UINT32_MAX );

        if( flagEdgeMask == readBack )
        {
            retState = PLAY_REQUEST_OK;
        }
        else
        {
            /* Register does not hold the value */
            retState = PLAY_REQUEST_ERROR;
        }
    }
    else
    {
        /* Previous step failed, no action required */
    }

    return ( retState );
}


/**
 * \brief Sets or clears a software input (atomic: PLAY_SWINSET / PLAY_SWINCLR are written, not read-modify-written).
 *
 * \param inputId [in]: Software input
 * \param level   [in]: Requested level
 * \return \ref PLAY_REQUEST_OK, \ref PLAY_REQUEST_ERROR for an invalid input or level, or when a previous write
 *         does not complete in time
 */
play_RequestState_t Play_Reg_Set_SoftwareInput( play_SoftwareInput_t inputId, play_Level_t level )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;

    if( PLAY_SOFTWARE_INPUT_CNT > inputId )
    {
        retState = Play_Reg_Wait_BusyClear( PLAY_MSR_SWINWBFS );
    }
    else
    {
        /* Invalid software input */
        retState = PLAY_REQUEST_ERROR;
    }

    if( PLAY_REQUEST_OK == retState )
    {
        const uint32_t inputMask = ( PLAY_REG_BIT_ONE << (uint32_t)inputId );

        if( PLAY_LEVEL_HIGH == level )
        {
            Play_Set_RegRaw( PLAY_REG_SWINSET, inputMask );
        }
        else
        {
            Play_Set_RegRaw( PLAY_REG_SWINCLR, inputMask );
        }
    }
    else
    {
        /* Invalid input or a previous write is still pending, nothing is written */
    }

    return ( retState );
}

/* ========================== LOCAL FUNCTIONS =============================== */

/**
 * \brief Waits (bounded) until a busy flag of PLAY_MSR is clear.
 *
 * \param busyMask [in]: Busy flag of PLAY_MSR
 * \return \ref PLAY_REQUEST_OK when the flag is clear, \ref PLAY_REQUEST_ERROR on the timeout (play clock stopped)
 */
static play_RequestState_t Play_Reg_Wait_BusyClear( uint32_t busyMask )
{
    play_RequestState_t retState = PLAY_REQUEST_ERROR;
    uint32_t            busy     = Play_Get_RegBit( PLAY_REG_MSR, busyMask );

    for( uint32_t idx = 0u; PLAY_REG_BUSY_TIMEOUT_RAW > idx; idx++ )
    {
        if( PLAY_REG_BITS_CLEAR != busy )
        {
            busy = Play_Get_RegBit( PLAY_REG_MSR, busyMask );
        }
        else
        {
            /* Flag is clear, the wait is over */
        }
    }

    if( PLAY_REG_BITS_CLEAR == busy )
    {
        retState = PLAY_REQUEST_OK;
    }
    else
    {
        /* Pending write did not complete in time */
        retState = PLAY_REQUEST_ERROR;
    }

    return ( retState );
}

#endif /* PLAY1 */
