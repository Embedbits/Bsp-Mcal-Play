/**
 * \author Mr.Nobody
 * \file Play.h
 * \ingroup Play
 * \brief Play module common functionality header file.
 *
 * This file contains the constants shared by the sources of the module: the hardware selection codes of the
 * logic element inputs and the position of the fields of the PLAY configuration registers, taken from
 * RM0517, chapter "Programmable logic array (PLAY)", tables 195 to 201 and section 24.6.
 *
 */

#ifndef PLAY_PLAY_H
#define PLAY_PLAY_H

#ifdef __cplusplus
extern "C" {
#endif

/* ============================= INCLUDES =================================== */
#include "Play_Types.h"                     /* Module types definitions       */
/* ============================= TYPEDEFS =================================== */

/* ========================= SYMBOLIC CONSTANTS ============================= */

/** Count of the registers of one register bank (filters, element registers, outputs) */
#define PLAY_BANK_REG_CNT                   ( 16u )

/** Hardware code of a logic element input that reads logic 0 on every element except the element 15 (RM Table 199) */
#define PLAY_SRC_CODE_ZERO                  ( 15u )

/** Hardware code of a logic element input that reads logic 0 on the element 15 (RM Table 199) */
#define PLAY_SRC_CODE_ZERO_ELEMENT_15       ( 3u )

/** Count of the direct outputs of the elements (first hardware codes of an element input source) */
#define PLAY_SRC_CODE_DIRECT_CNT            ( 16u )

/** Bit width of the input selection field of the element register 2 (INx_SEL and CK_SEL) */
#define PLAY_LECFG2_SEL_BIT_WIDTH           ( 6u )

/** Count of the bits of one flag register (every flag, output and software input has one bit) */
#define PLAY_FLAG_BIT_CNT                   ( 32u )

/* ========================= EXPORTED MACROS ================================ */

/* ========================= EXPORTED VARIABLES ============================= */

/* ======================== EXPORTED FUNCTIONS ============================== */

#ifdef __cplusplus
}
#endif

#endif /* PLAY_PLAY_H */
