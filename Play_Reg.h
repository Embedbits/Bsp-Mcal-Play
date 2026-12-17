/**
 * \author Mr.Nobody
 * \file Play_Reg.h
 * \ingroup Play
 * \brief Play module Reg component header file.
 *
 * This component contains functionality for register operations. It is private
 * to the module (the register access is not shared with other modules).
 *
 */

#ifndef PLAY_REG_PLAY_REG_H
#define PLAY_REG_PLAY_REG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ============================= INCLUDES =================================== */
#include "Play_Types.h"                     /* Module types definition        */
/* ============================= TYPEDEFS =================================== */

/** \brief List of the single PLAY registers */
typedef enum
{
    PLAY_REG_CFGCR = 0u, /**< PLAY configuration control register           */
    PLAY_REG_SWINSET,    /**< PLAY software input set register              */
    PLAY_REG_SWINCLR,    /**< PLAY software input clear register            */
    PLAY_REG_OSR,        /**< PLAY output status register                   */
    PLAY_REG_FLSTAT,     /**< PLAY flag status register                     */
    PLAY_REG_FLCLR,      /**< PLAY flag clear register                      */
    PLAY_REG_FLIER,      /**< PLAY flag interrupt enable register           */
    PLAY_REG_FLCTL,      /**< PLAY flag control register                    */
    PLAY_REG_MSR,        /**< PLAY miscellaneous status register            */
    PLAY_REG_CNT         /**< Count of available single PLAY registers      */
}   play_RegId_t;

/** \brief List of the PLAY register banks (16 registers each, one per element, input or output) */
typedef enum
{
    PLAY_BANK_FILTCFG = 0u, /**< PLAY filter configuration registers           */
    PLAY_BANK_LECFG1,       /**< PLAY logic element configuration registers 1  */
    PLAY_BANK_LECFG2,       /**< PLAY logic element configuration registers 2  */
    PLAY_BANK_OUTCFG,       /**< PLAY output configuration registers           */
    PLAY_BANK_CNT           /**< Count of available PLAY register banks        */
}   play_RegBank_t;

/** \brief Raw hardware selection codes of one logic element (RM Tables 199 and 200) */
typedef struct
{
    play_Lut_t Lut;                             /**< Truth table                        */
    uint32_t   InputCode[ PLAY_ELEMENT_INPUT_CNT ]; /**< Selection codes of the four inputs */
    uint32_t   ClockCode;                       /**< Selection code of the clock enable */
}   play_RegElement_t;

/* ========================= SYMBOLIC CONSTANTS ============================= */

/* ========================= EXPORTED MACROS ================================ */

/* ========================= EXPORTED VARIABLES ============================= */

/* ======================== EXPORTED FUNCTIONS ============================== */

/* ---------------------------- Generic accessors --------------------------- */

void                 Play_Set_RegBit             ( play_RegId_t regId, uint32_t bitMask );
void                 Play_Reset_RegBit           ( play_RegId_t regId, uint32_t bitMask );
uint32_t             Play_Get_RegBit             ( play_RegId_t regId, uint32_t bitMask );

void                 Play_Set_RegVal             ( play_RegId_t regId, uint32_t regMask, uint32_t regValue );
uint32_t             Play_Get_RegVal             ( play_RegId_t regId, uint32_t regMask );

void                 Play_Set_RegRaw             ( play_RegId_t regId, uint32_t regValue );

play_RequestState_t  Play_Set_BankVal            ( play_RegBank_t bankId, uint32_t regIndex, uint32_t regValue );
play_RequestState_t  Play_Get_BankVal            ( play_RegBank_t bankId,
                                                   uint32_t regIndex,
                                                   uint32_t * const regValue );

/* ----------------------------- Register protocol --------------------------- */

play_RequestState_t  Play_Reg_Set_Unlock         ( play_FunctionState_t unlockState );
play_FunctionState_t Play_Reg_Get_Unlock         ( void );

play_RequestState_t  Play_Reg_Set_Element        ( play_ElementId_t elementId,
                                                   const play_RegElement_t * const element );
play_RequestState_t  Play_Reg_Get_Element        ( play_ElementId_t elementId, play_RegElement_t * const element );

play_RequestState_t  Play_Reg_Set_Input          ( play_InputId_t inputId, const play_Input_t * const input );

play_RequestState_t  Play_Reg_Set_FlagCtl        ( uint32_t flagEdgeMask );
play_RequestState_t  Play_Reg_Set_SoftwareInput  ( play_SoftwareInput_t inputId, play_Level_t level );

#ifdef __cplusplus
}
#endif

#endif /* PLAY_REG_PLAY_REG_H */
