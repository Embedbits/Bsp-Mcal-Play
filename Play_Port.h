/**
 * \author Mr.Nobody
 * \file Play_Port.h
 * \ingroup Play
 * \brief Play module public functionality
 *
 * This file contains all available public functionality, any other files shall not
 * be used outside of the module.
 *
 */

#ifndef PLAY_PLAY_PORT_H
#define PLAY_PLAY_PORT_H

#ifdef __cplusplus
extern "C" {
#endif

/* ============================== INCLUDES ================================== */
#include "Play_Types.h"                     /* Module types definition        */
/* ============================== TYPEDEFS ================================== */

/* ========================== SYMBOLIC CONSTANTS ============================ */

/* ========================== EXPORTED MACROS =============================== */

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */

play_ModuleVersion_t Play_Get_ModuleVersion  ( void );

play_RequestState_t  Play_Init               ( const play_Config_t * const playConfig );
play_RequestState_t  Play_Deinit             ( void );
void                 Play_Task               ( void );
play_RequestState_t  Play_Get_DefaultConfig  ( play_Config_t * const playConfig );

/* ------------------------------- Configuration ------------------------------ */

play_RequestState_t  Play_Set_Config         ( const play_Config_t * const playConfig );
play_RequestState_t  Play_Set_Element        ( play_ElementId_t elementId, const play_Element_t * const element );
play_RequestState_t  Play_Get_Element        ( play_ElementId_t elementId, play_Element_t * const element );
play_RequestState_t  Play_Set_InputConditioning( play_InputId_t inputId, const play_Input_t * const input );
play_RequestState_t  Play_Set_Lock           ( void );
play_RequestState_t  Play_Get_LockState      ( play_FunctionState_t * const lockState );

/* --------------------------------- Control ---------------------------------- */

play_RequestState_t  Play_Set_Active         ( void );
play_RequestState_t  Play_Set_Inactive       ( void );
play_RequestState_t  Play_Get_State          ( play_State_t * const playState );

/* ---------------------------- Software interface ---------------------------- */

play_RequestState_t  Play_Set_SoftwareInput  ( play_SoftwareInput_t inputId, play_Level_t level );
play_RequestState_t  Play_Get_Output         ( play_OutputId_t outputId, play_Level_t * const level );
play_RequestState_t  Play_Get_Flag           ( play_FlagId_t flagId, play_FlagState_t * const flagState );
play_RequestState_t  Play_Set_FlagClear      ( play_FlagId_t flagId );

/* --------------------------------- Interrupts ------------------------------- */

play_RequestState_t  Play_Set_IrqPriority    ( play_IrqPrio_t irqPriority );
play_RequestState_t  Play_Get_IrqPriority    ( play_IrqPrio_t * const irqPriority );

/* ----------------------------------- Pins ----------------------------------- */

play_RequestState_t  Play_InitInputGpio      ( play_InputPin_t inputPin );
play_RequestState_t  Play_InitOutputGpio     ( play_OutputPin_t outputPin );

#ifdef __cplusplus
}
#endif

#endif /* PLAY_PLAY_PORT_H */
