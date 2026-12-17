/**
 * \defgroup Play Play
 * \brief Play module
 *
 * \author Mr.Nobody
 * \file Play_Types.h
 * \ingroup Play
 * \brief Play module global types definition
 *
 * This file contains the types definitions used across the module and are
 * available for other modules through the Port file. The interface is
 * identical for all families (RM0517, PLAY chapter).
 *
 */

#ifndef PLAY_PLAY_TYPES_H
#define PLAY_PLAY_TYPES_H
/* ============================== INCLUDES ================================== */
#include "stdint.h"                         /* Standard integer types         */
#include "Gpio_Port.h"                      /* Port, pin, alternate function  */
/* ========================== SYMBOLIC CONSTANTS ============================ */

/** Null pointer definition */
#define PLAY_NULL_PTR                       ( ( void* ) 0u )

/** Count of the inputs of one logic element (the four inputs of the look-up table) */
#define PLAY_ELEMENT_INPUT_CNT              ( 4u )

/* ----------------------- Truth tables of common functions ------------------ */

/**
 * Bit n of a truth table is the output for the input combination n, the input 0 of the element is the bit 0 of n
 * and the input 3 is the bit 3 of n. An input that is not named in the function must not change the output, the
 * tables below are written that way.
 */

/** out = in0 AND in1 */
#define PLAY_LUT_AND2                       ( 0x8888u )

/** out = in0 OR in1 */
#define PLAY_LUT_OR2                        ( 0xEEEEu )

/** out = in0 XOR in1 */
#define PLAY_LUT_XOR2                       ( 0x6666u )

/** out = in0 AND NOT in1 */
#define PLAY_LUT_A_AND_NOT_B                ( 0x2222u )

/** out = in2 ? in1 : in0 (multiplexer, the input 2 selects) */
#define PLAY_LUT_MUX                        ( 0xCACAu )

/** out = in0 OR ( in2 AND NOT in1 ) - latch: in0 sets, in1 clears, in2 is the feedback of the own output */
#define PLAY_LUT_SET_RESET_LATCH            ( 0xBABAu )

/* ========================== EXPORTED MACROS =============================== */

/** Bit offset of the port in an encoded pin value */
#define PLAY_BIT_MASK_PORT_BIT_OFFSET       ( 10u )

/** Bit offset of the pin in an encoded pin value */
#define PLAY_BIT_MASK_PIN_BIT_OFFSET        ( 5u )

/** Bit offset of the alternate function in an encoded pin value */
#define PLAY_BIT_MASK_AF_BIT_OFFSET         ( 0u )

/** Encodes a pin configuration into a single bit-mask (only used by the pin lists below) */
#define PLAY_PIN_BIT_MASK_ENCODE( PORT_ID, PIN_ID, AF_ID ) \
            ( ( (uint32_t)(PORT_ID) << PLAY_BIT_MASK_PORT_BIT_OFFSET ) | \
              ( (uint32_t)(PIN_ID)  << PLAY_BIT_MASK_PIN_BIT_OFFSET  ) | \
              ( (uint32_t)(AF_ID)   << PLAY_BIT_MASK_AF_BIT_OFFSET   )   )

/** Extracts the port from an encoded pin value */
#define PLAY_BIT_MASK_DECODE_PORT( CODED_VAL ) \
            ( ( (uint32_t)(CODED_VAL) >> PLAY_BIT_MASK_PORT_BIT_OFFSET ) & 0x1Fu )

/** Extracts the pin from an encoded pin value */
#define PLAY_BIT_MASK_DECODE_PIN( CODED_VAL ) \
            ( ( (uint32_t)(CODED_VAL) >> PLAY_BIT_MASK_PIN_BIT_OFFSET ) & 0x1Fu )

/** Extracts the alternate function from an encoded pin value */
#define PLAY_BIT_MASK_DECODE_AF( CODED_VAL ) \
            ( ( (uint32_t)(CODED_VAL) >> PLAY_BIT_MASK_AF_BIT_OFFSET ) & 0x1Fu )

/** Bit offset of the array input in an encoded pre-multiplexer selection */
#define PLAY_PREMUX_INPUT_BIT_OFFSET        ( 3u )

/** Mask of the selection code PLAY_FILTnCFG.PREMUXSEL in an encoded pre-multiplexer selection */
#define PLAY_PREMUX_SEL_MASK                ( 0x7u )

/** Encodes an array input and its selection code into a pre-multiplexer selection (only used by the list below) */
#define PLAY_PREMUX_ENCODE( INPUT_ID, SEL_ID ) \
            ( ( (uint32_t)(INPUT_ID) << PLAY_PREMUX_INPUT_BIT_OFFSET ) | \
              ( (uint32_t)(SEL_ID)   &  PLAY_PREMUX_SEL_MASK         )   )

/** Extracts the array input from an encoded pre-multiplexer selection */
#define PLAY_PREMUX_DECODE_INPUT( CODED_VAL ) \
            ( (uint32_t)(CODED_VAL) >> PLAY_PREMUX_INPUT_BIT_OFFSET )

/** Extracts the selection code PLAY_FILTnCFG.PREMUXSEL from an encoded pre-multiplexer selection */
#define PLAY_PREMUX_DECODE_SEL( CODED_VAL ) \
            ( (uint32_t)(CODED_VAL) & PLAY_PREMUX_SEL_MASK )

/* ============================== TYPEDEFS ================================== */

/** \brief Type signaling major version of SW module */
typedef uint8_t play_MajorVersion_t;

/** \brief Type signaling minor version of SW module */
typedef uint8_t play_MinorVersion_t;

/** \brief Type signaling patch version of SW module */
typedef uint8_t play_PatchVersion_t;

/** \brief Type signaling actual version of SW module */
typedef struct
{
    play_MajorVersion_t Major; /**< Major version */
    play_MinorVersion_t Minor; /**< Minor version */
    play_PatchVersion_t Patch; /**< Patch version */
}   play_ModuleVersion_t;

/** \brief Function status enumeration */
typedef enum
{
    PLAY_FUNCTION_INACTIVE = 0u, /**< Function status is inactive */
    PLAY_FUNCTION_ACTIVE         /**< Function status is active   */
}   play_FunctionState_t;

/** \brief Enumeration used to signal request processing state */
typedef enum
{
    PLAY_REQUEST_ERROR = 0u, /**< Processing request failed  */
    PLAY_REQUEST_OK          /**< Processing request succeed */
}   play_RequestState_t;

/** \brief Flag state enumeration */
typedef enum
{
    PLAY_FLAG_INACTIVE = 0u, /**< Flag is not set */
    PLAY_FLAG_ACTIVE         /**< Flag is set     */
}   play_FlagState_t;

/** \brief Logic level of a software input or of an output */
typedef enum
{
    PLAY_LEVEL_LOW = 0u, /**< Logic level low  */
    PLAY_LEVEL_HIGH      /**< Logic level high */
}   play_Level_t;

/** \brief Module state, the logic elements run only in the state \ref PLAY_STATE_ACTIVE */
typedef enum
{
    PLAY_STATE_UNINIT = 0u, /**< \ref Play_Init was not called (or failed)                          */
    PLAY_STATE_INACTIVE,    /**< Configuration is writable, the registers of the elements are held in reset */
    PLAY_STATE_ACTIVE       /**< Configuration is write protected, the array runs                   */
}   play_State_t;

/** \brief Truth table of a logic element, bit n is the output for the input combination n */
typedef uint16_t play_Lut_t;

/** \brief Minimum pulse width of an input filter in cycles of the play clock, 0 bypasses the filter */
typedef uint8_t play_FilterWidth_t;

/** \brief Interrupt priority of the PLAY global interrupt (same range as \ref nvic_IrqPrio_t) */
typedef uint8_t play_IrqPrio_t;

/** \brief Kernel clock source of the array (play clock) */
typedef enum
{
    PLAY_CLK_SRC_PCLK3 = 0u, /**< APB3 clock (PCLK3)                          */
    PLAY_CLK_SRC_PLL2P,      /**< Phase Locked Loop 2 output P (PLL2P)        */
    PLAY_CLK_SRC_PLL3R,      /**< Phase Locked Loop 3 output R (PLL3R)        */
    PLAY_CLK_SRC_LSE,        /**< Low Speed External oscillator (LSE)         */
    PLAY_CLK_SRC_LSI,        /**< Low Speed Internal oscillator (LSI)         */
    PLAY_CLK_SRC_CLKP,       /**< Low-Power Clock Domain (PER)                */
    PLAY_CLK_SRC_UNUSED,     /**< Not a valid clock source                    */
    PLAY_CLK_SRC_CNT         /**< Count of available clock sources            */
}   play_ClkSource_t;

/** \brief Logic elements of the array */
typedef enum
{
    PLAY_ELEMENT_0 = 0u, /**< Logic element 0  */
    PLAY_ELEMENT_1,      /**< Logic element 1  */
    PLAY_ELEMENT_2,      /**< Logic element 2  */
    PLAY_ELEMENT_3,      /**< Logic element 3  */
    PLAY_ELEMENT_4,      /**< Logic element 4  */
    PLAY_ELEMENT_5,      /**< Logic element 5  */
    PLAY_ELEMENT_6,      /**< Logic element 6  */
    PLAY_ELEMENT_7,      /**< Logic element 7  */
    PLAY_ELEMENT_8,      /**< Logic element 8  */
    PLAY_ELEMENT_9,      /**< Logic element 9  */
    PLAY_ELEMENT_10,     /**< Logic element 10 */
    PLAY_ELEMENT_11,     /**< Logic element 11 */
    PLAY_ELEMENT_12,     /**< Logic element 12 */
    PLAY_ELEMENT_13,     /**< Logic element 13 */
    PLAY_ELEMENT_14,     /**< Logic element 14 */
    PLAY_ELEMENT_15,     /**< Logic element 15 */
    PLAY_ELEMENT_CNT     /**< Count of available logic elements */
}   play_ElementId_t;

/** \brief Inputs of the logic array (after the pre-multiplexer, the filter and the edge detection) */
typedef enum
{
    PLAY_INPUT_0 = 0u, /**< Array input 0  */
    PLAY_INPUT_1,      /**< Array input 1  */
    PLAY_INPUT_2,      /**< Array input 2  */
    PLAY_INPUT_3,      /**< Array input 3  */
    PLAY_INPUT_4,      /**< Array input 4  */
    PLAY_INPUT_5,      /**< Array input 5  */
    PLAY_INPUT_6,      /**< Array input 6  */
    PLAY_INPUT_7,      /**< Array input 7  */
    PLAY_INPUT_8,      /**< Array input 8  */
    PLAY_INPUT_9,      /**< Array input 9  */
    PLAY_INPUT_10,     /**< Array input 10 */
    PLAY_INPUT_11,     /**< Array input 11 */
    PLAY_INPUT_12,     /**< Array input 12 */
    PLAY_INPUT_13,     /**< Array input 13 */
    PLAY_INPUT_14,     /**< Array input 14 */
    PLAY_INPUT_15,     /**< Array input 15 */
    PLAY_INPUT_CNT     /**< Count of available array inputs */
}   play_InputId_t;

/** \brief Outputs of the logic array, every output has fixed destinations (pin and internal signals, RM Table 196) */
typedef enum
{
    PLAY_OUTPUT_0 = 0u, /**< Array output 0  */
    PLAY_OUTPUT_1,      /**< Array output 1  */
    PLAY_OUTPUT_2,      /**< Array output 2  */
    PLAY_OUTPUT_3,      /**< Array output 3  */
    PLAY_OUTPUT_4,      /**< Array output 4  */
    PLAY_OUTPUT_5,      /**< Array output 5  */
    PLAY_OUTPUT_6,      /**< Array output 6  */
    PLAY_OUTPUT_7,      /**< Array output 7  */
    PLAY_OUTPUT_8,      /**< Array output 8  */
    PLAY_OUTPUT_9,      /**< Array output 9  */
    PLAY_OUTPUT_10,     /**< Array output 10 */
    PLAY_OUTPUT_11,     /**< Array output 11 */
    PLAY_OUTPUT_12,     /**< Array output 12 */
    PLAY_OUTPUT_13,     /**< Array output 13 */
    PLAY_OUTPUT_14,     /**< Array output 14 */
    PLAY_OUTPUT_15,     /**< Array output 15 */
    PLAY_OUTPUT_CNT     /**< Count of available array outputs */
}   play_OutputId_t;

/** \brief Software controlled inputs of the logic array */
typedef enum
{
    PLAY_SOFTWARE_INPUT_0 = 0u, /**< Software input 0  */
    PLAY_SOFTWARE_INPUT_1,      /**< Software input 1  */
    PLAY_SOFTWARE_INPUT_2,      /**< Software input 2  */
    PLAY_SOFTWARE_INPUT_3,      /**< Software input 3  */
    PLAY_SOFTWARE_INPUT_4,      /**< Software input 4  */
    PLAY_SOFTWARE_INPUT_5,      /**< Software input 5  */
    PLAY_SOFTWARE_INPUT_6,      /**< Software input 6  */
    PLAY_SOFTWARE_INPUT_7,      /**< Software input 7  */
    PLAY_SOFTWARE_INPUT_8,      /**< Software input 8  */
    PLAY_SOFTWARE_INPUT_9,      /**< Software input 9  */
    PLAY_SOFTWARE_INPUT_10,     /**< Software input 10 */
    PLAY_SOFTWARE_INPUT_11,     /**< Software input 11 */
    PLAY_SOFTWARE_INPUT_12,     /**< Software input 12 */
    PLAY_SOFTWARE_INPUT_13,     /**< Software input 13 */
    PLAY_SOFTWARE_INPUT_14,     /**< Software input 14 */
    PLAY_SOFTWARE_INPUT_15,     /**< Software input 15 */
    PLAY_SOFTWARE_INPUT_CNT     /**< Count of available software inputs */
}   play_SoftwareInput_t;

/**
 * \brief Sources of a logic element input (the value is the hardware selection code, RM Table 199).
 *
 * A direct output of an element can be used only by the elements that are placed after it in the cascade
 * (left to right inside a group of four, see the module README); \ref Play_Set_Config rejects the others.
 */
typedef enum
{
    PLAY_SRC_DIRECT_0      =  0u, /**< Direct (combinatorial) output of the element 0   */
    PLAY_SRC_DIRECT_1      =  1u, /**< Direct (combinatorial) output of the element 1   */
    PLAY_SRC_DIRECT_2      =  2u, /**< Direct (combinatorial) output of the element 2   */
    PLAY_SRC_DIRECT_3      =  3u, /**< Direct (combinatorial) output of the element 3   */
    PLAY_SRC_DIRECT_4      =  4u, /**< Direct (combinatorial) output of the element 4   */
    PLAY_SRC_DIRECT_5      =  5u, /**< Direct (combinatorial) output of the element 5   */
    PLAY_SRC_DIRECT_6      =  6u, /**< Direct (combinatorial) output of the element 6   */
    PLAY_SRC_DIRECT_7      =  7u, /**< Direct (combinatorial) output of the element 7   */
    PLAY_SRC_DIRECT_8      =  8u, /**< Direct (combinatorial) output of the element 8   */
    PLAY_SRC_DIRECT_9      =  9u, /**< Direct (combinatorial) output of the element 9   */
    PLAY_SRC_DIRECT_10     = 10u, /**< Direct (combinatorial) output of the element 10  */
    PLAY_SRC_DIRECT_11     = 11u, /**< Direct (combinatorial) output of the element 11  */
    PLAY_SRC_DIRECT_12     = 12u, /**< Direct (combinatorial) output of the element 12  */
    PLAY_SRC_DIRECT_13     = 13u, /**< Direct (combinatorial) output of the element 13  */
    PLAY_SRC_DIRECT_14     = 14u, /**< Direct (combinatorial) output of the element 14  */
    PLAY_SRC_DIRECT_15     = 15u, /**< Direct (combinatorial) output of the element 15  */
    PLAY_SRC_REGISTERED_0  = 16u, /**< Registered output of the element 0               */
    PLAY_SRC_REGISTERED_1  = 17u, /**< Registered output of the element 1               */
    PLAY_SRC_REGISTERED_2  = 18u, /**< Registered output of the element 2               */
    PLAY_SRC_REGISTERED_3  = 19u, /**< Registered output of the element 3               */
    PLAY_SRC_REGISTERED_4  = 20u, /**< Registered output of the element 4               */
    PLAY_SRC_REGISTERED_5  = 21u, /**< Registered output of the element 5               */
    PLAY_SRC_REGISTERED_6  = 22u, /**< Registered output of the element 6               */
    PLAY_SRC_REGISTERED_7  = 23u, /**< Registered output of the element 7               */
    PLAY_SRC_REGISTERED_8  = 24u, /**< Registered output of the element 8               */
    PLAY_SRC_REGISTERED_9  = 25u, /**< Registered output of the element 9               */
    PLAY_SRC_REGISTERED_10 = 26u, /**< Registered output of the element 10              */
    PLAY_SRC_REGISTERED_11 = 27u, /**< Registered output of the element 11              */
    PLAY_SRC_REGISTERED_12 = 28u, /**< Registered output of the element 12              */
    PLAY_SRC_REGISTERED_13 = 29u, /**< Registered output of the element 13              */
    PLAY_SRC_REGISTERED_14 = 30u, /**< Registered output of the element 14              */
    PLAY_SRC_REGISTERED_15 = 31u, /**< Registered output of the element 15              */
    PLAY_SRC_INPUT_0       = 32u, /**< Array input 0 (pin or peripheral signal)         */
    PLAY_SRC_INPUT_1       = 33u, /**< Array input 1 (pin or peripheral signal)         */
    PLAY_SRC_INPUT_2       = 34u, /**< Array input 2 (pin or peripheral signal)         */
    PLAY_SRC_INPUT_3       = 35u, /**< Array input 3 (pin or peripheral signal)         */
    PLAY_SRC_INPUT_4       = 36u, /**< Array input 4 (pin or peripheral signal)         */
    PLAY_SRC_INPUT_5       = 37u, /**< Array input 5 (pin or peripheral signal)         */
    PLAY_SRC_INPUT_6       = 38u, /**< Array input 6 (pin or peripheral signal)         */
    PLAY_SRC_INPUT_7       = 39u, /**< Array input 7 (pin or peripheral signal)         */
    PLAY_SRC_INPUT_8       = 40u, /**< Array input 8 (pin or peripheral signal)         */
    PLAY_SRC_INPUT_9       = 41u, /**< Array input 9 (pin or peripheral signal)         */
    PLAY_SRC_INPUT_10      = 42u, /**< Array input 10 (pin or peripheral signal)        */
    PLAY_SRC_INPUT_11      = 43u, /**< Array input 11 (pin or peripheral signal)        */
    PLAY_SRC_INPUT_12      = 44u, /**< Array input 12 (pin or peripheral signal)        */
    PLAY_SRC_INPUT_13      = 45u, /**< Array input 13 (pin or peripheral signal)        */
    PLAY_SRC_INPUT_14      = 46u, /**< Array input 14 (pin or peripheral signal)        */
    PLAY_SRC_INPUT_15      = 47u, /**< Array input 15 (pin or peripheral signal)        */
    PLAY_SRC_SOFTWARE_0    = 48u, /**< Software input 0                                 */
    PLAY_SRC_SOFTWARE_1    = 49u, /**< Software input 1                                 */
    PLAY_SRC_SOFTWARE_2    = 50u, /**< Software input 2                                 */
    PLAY_SRC_SOFTWARE_3    = 51u, /**< Software input 3                                 */
    PLAY_SRC_SOFTWARE_4    = 52u, /**< Software input 4                                 */
    PLAY_SRC_SOFTWARE_5    = 53u, /**< Software input 5                                 */
    PLAY_SRC_SOFTWARE_6    = 54u, /**< Software input 6                                 */
    PLAY_SRC_SOFTWARE_7    = 55u, /**< Software input 7                                 */
    PLAY_SRC_SOFTWARE_8    = 56u, /**< Software input 8                                 */
    PLAY_SRC_SOFTWARE_9    = 57u, /**< Software input 9                                 */
    PLAY_SRC_SOFTWARE_10   = 58u, /**< Software input 10                                */
    PLAY_SRC_SOFTWARE_11   = 59u, /**< Software input 11                                */
    PLAY_SRC_SOFTWARE_12   = 60u, /**< Software input 12                                */
    PLAY_SRC_SOFTWARE_13   = 61u, /**< Software input 13                                */
    PLAY_SRC_SOFTWARE_14   = 62u, /**< Software input 14                                */
    PLAY_SRC_SOFTWARE_15   = 63u, /**< Software input 15                                */
    PLAY_SRC_ZERO          = 64u, /**< Constant logic 0 (the module selects a code that reads 0 on the element) */
    PLAY_SRC_CNT           = 65u  /**< Count of available sources                       */
}   play_Source_t;

/**
 * \brief Clock enable of the register of a logic element (the value is the hardware selection code, RM Table 200).
 *
 * The register of the element takes over its truth table output at every play clock cycle in which the selected
 * signal is high. The registered output of the element itself cannot be selected.
 */
typedef enum
{
    PLAY_CE_DISABLED       =  0u, /**< Register is never clocked (clock disabled)                    */
    PLAY_CE_ALWAYS         =  1u, /**< Register is clocked at every play clock cycle                 */
    PLAY_CE_SOFTWARE_WRITE =  2u, /**< One cycle after every write of the software inputs            */
    PLAY_CE_REGISTERED_0   = 16u, /**< Registered output of the element 0                            */
    PLAY_CE_REGISTERED_1   = 17u, /**< Registered output of the element 1                            */
    PLAY_CE_REGISTERED_2   = 18u, /**< Registered output of the element 2                            */
    PLAY_CE_REGISTERED_3   = 19u, /**< Registered output of the element 3                            */
    PLAY_CE_REGISTERED_4   = 20u, /**< Registered output of the element 4                            */
    PLAY_CE_REGISTERED_5   = 21u, /**< Registered output of the element 5                            */
    PLAY_CE_REGISTERED_6   = 22u, /**< Registered output of the element 6                            */
    PLAY_CE_REGISTERED_7   = 23u, /**< Registered output of the element 7                            */
    PLAY_CE_REGISTERED_8   = 24u, /**< Registered output of the element 8                            */
    PLAY_CE_REGISTERED_9   = 25u, /**< Registered output of the element 9                            */
    PLAY_CE_REGISTERED_10  = 26u, /**< Registered output of the element 10                           */
    PLAY_CE_REGISTERED_11  = 27u, /**< Registered output of the element 11                           */
    PLAY_CE_REGISTERED_12  = 28u, /**< Registered output of the element 12                           */
    PLAY_CE_REGISTERED_13  = 29u, /**< Registered output of the element 13                           */
    PLAY_CE_REGISTERED_14  = 30u, /**< Registered output of the element 14                           */
    PLAY_CE_REGISTERED_15  = 31u, /**< Registered output of the element 15                           */
    PLAY_CE_INPUT_0        = 32u, /**< Array input 0                                                 */
    PLAY_CE_INPUT_1        = 33u, /**< Array input 1                                                 */
    PLAY_CE_INPUT_2        = 34u, /**< Array input 2                                                 */
    PLAY_CE_INPUT_3        = 35u, /**< Array input 3                                                 */
    PLAY_CE_INPUT_4        = 36u, /**< Array input 4                                                 */
    PLAY_CE_INPUT_5        = 37u, /**< Array input 5                                                 */
    PLAY_CE_INPUT_6        = 38u, /**< Array input 6                                                 */
    PLAY_CE_INPUT_7        = 39u, /**< Array input 7                                                 */
    PLAY_CE_INPUT_8        = 40u, /**< Array input 8                                                 */
    PLAY_CE_INPUT_9        = 41u, /**< Array input 9                                                 */
    PLAY_CE_INPUT_10       = 42u, /**< Array input 10                                                */
    PLAY_CE_INPUT_11       = 43u, /**< Array input 11                                                */
    PLAY_CE_INPUT_12       = 44u, /**< Array input 12                                                */
    PLAY_CE_INPUT_13       = 45u, /**< Array input 13                                                */
    PLAY_CE_INPUT_14       = 46u, /**< Array input 14                                                */
    PLAY_CE_INPUT_15       = 47u, /**< Array input 15                                                */
    PLAY_CE_SOFTWARE_0     = 48u, /**< Software input 0                                              */
    PLAY_CE_SOFTWARE_1     = 49u, /**< Software input 1                                              */
    PLAY_CE_SOFTWARE_2     = 50u, /**< Software input 2                                              */
    PLAY_CE_SOFTWARE_3     = 51u, /**< Software input 3                                              */
    PLAY_CE_SOFTWARE_4     = 52u, /**< Software input 4                                              */
    PLAY_CE_SOFTWARE_5     = 53u, /**< Software input 5                                              */
    PLAY_CE_SOFTWARE_6     = 54u, /**< Software input 6                                              */
    PLAY_CE_SOFTWARE_7     = 55u, /**< Software input 7                                              */
    PLAY_CE_SOFTWARE_8     = 56u, /**< Software input 8                                              */
    PLAY_CE_SOFTWARE_9     = 57u, /**< Software input 9                                              */
    PLAY_CE_SOFTWARE_10    = 58u, /**< Software input 10                                             */
    PLAY_CE_SOFTWARE_11    = 59u, /**< Software input 11                                             */
    PLAY_CE_SOFTWARE_12    = 60u, /**< Software input 12                                             */
    PLAY_CE_SOFTWARE_13    = 61u, /**< Software input 13                                             */
    PLAY_CE_SOFTWARE_14    = 62u, /**< Software input 14                                             */
    PLAY_CE_SOFTWARE_15    = 63u, /**< Software input 15                                             */
    PLAY_CE_CNT            = 64u  /**< Count of the clock enable codes (the codes 3 to 15 are reserved) */
}   play_ClockEnable_t;

/** \brief Source of an array output (the value is the hardware selection code, RM Table 201) */
typedef enum
{
    PLAY_OUT_SRC_DIRECT_0      =  0u, /**< Direct (combinatorial) output of the element 0  */
    PLAY_OUT_SRC_DIRECT_1      =  1u, /**< Direct (combinatorial) output of the element 1  */
    PLAY_OUT_SRC_DIRECT_2      =  2u, /**< Direct (combinatorial) output of the element 2  */
    PLAY_OUT_SRC_DIRECT_3      =  3u, /**< Direct (combinatorial) output of the element 3  */
    PLAY_OUT_SRC_DIRECT_4      =  4u, /**< Direct (combinatorial) output of the element 4  */
    PLAY_OUT_SRC_DIRECT_5      =  5u, /**< Direct (combinatorial) output of the element 5  */
    PLAY_OUT_SRC_DIRECT_6      =  6u, /**< Direct (combinatorial) output of the element 6  */
    PLAY_OUT_SRC_DIRECT_7      =  7u, /**< Direct (combinatorial) output of the element 7  */
    PLAY_OUT_SRC_DIRECT_8      =  8u, /**< Direct (combinatorial) output of the element 8  */
    PLAY_OUT_SRC_DIRECT_9      =  9u, /**< Direct (combinatorial) output of the element 9  */
    PLAY_OUT_SRC_DIRECT_10     = 10u, /**< Direct (combinatorial) output of the element 10 */
    PLAY_OUT_SRC_DIRECT_11     = 11u, /**< Direct (combinatorial) output of the element 11 */
    PLAY_OUT_SRC_DIRECT_12     = 12u, /**< Direct (combinatorial) output of the element 12 */
    PLAY_OUT_SRC_DIRECT_13     = 13u, /**< Direct (combinatorial) output of the element 13 */
    PLAY_OUT_SRC_DIRECT_14     = 14u, /**< Direct (combinatorial) output of the element 14 */
    PLAY_OUT_SRC_DIRECT_15     = 15u, /**< Direct (combinatorial) output of the element 15 */
    PLAY_OUT_SRC_REGISTERED_0  = 16u, /**< Registered output of the element 0              */
    PLAY_OUT_SRC_REGISTERED_1  = 17u, /**< Registered output of the element 1              */
    PLAY_OUT_SRC_REGISTERED_2  = 18u, /**< Registered output of the element 2              */
    PLAY_OUT_SRC_REGISTERED_3  = 19u, /**< Registered output of the element 3              */
    PLAY_OUT_SRC_REGISTERED_4  = 20u, /**< Registered output of the element 4              */
    PLAY_OUT_SRC_REGISTERED_5  = 21u, /**< Registered output of the element 5              */
    PLAY_OUT_SRC_REGISTERED_6  = 22u, /**< Registered output of the element 6              */
    PLAY_OUT_SRC_REGISTERED_7  = 23u, /**< Registered output of the element 7              */
    PLAY_OUT_SRC_REGISTERED_8  = 24u, /**< Registered output of the element 8              */
    PLAY_OUT_SRC_REGISTERED_9  = 25u, /**< Registered output of the element 9              */
    PLAY_OUT_SRC_REGISTERED_10 = 26u, /**< Registered output of the element 10             */
    PLAY_OUT_SRC_REGISTERED_11 = 27u, /**< Registered output of the element 11             */
    PLAY_OUT_SRC_REGISTERED_12 = 28u, /**< Registered output of the element 12             */
    PLAY_OUT_SRC_REGISTERED_13 = 29u, /**< Registered output of the element 13             */
    PLAY_OUT_SRC_REGISTERED_14 = 30u, /**< Registered output of the element 14             */
    PLAY_OUT_SRC_REGISTERED_15 = 31u, /**< Registered output of the element 15             */
    PLAY_OUT_SRC_CNT           = 32u  /**< Count of available output sources               */
}   play_OutputSource_t;

/**
 * \brief Signal connected to an array input by its pre-multiplexer (RM0517 Table 195, RM0481 Table 183, same on all
 *        lines with PLAY)
 *
 * The internal signals differ per array input: a value PLAY_PREMUX_INn_... is valid only for the array input n
 * (comment: input n, PREMUXSEL code, RM signal name). \ref PLAY_PREMUX_PIN (code 0) is valid for every input.
 */
typedef enum
{
    PLAY_PREMUX_PIN              = PLAY_PREMUX_ENCODE( PLAY_INPUT_0,  0u ), /**< Pin PLAY_INn of the input n     */
    PLAY_PREMUX_IN0_TIM2_TRGO    = PLAY_PREMUX_ENCODE( PLAY_INPUT_0,  1u ), /**< Input 0, code 1: tim2_trgo      */
    PLAY_PREMUX_IN0_TIM3_TRGO    = PLAY_PREMUX_ENCODE( PLAY_INPUT_0,  2u ), /**< Input 0, code 2: tim3_trgo      */
    PLAY_PREMUX_IN0_SPI1_MOSI    = PLAY_PREMUX_ENCODE( PLAY_INPUT_0,  3u ), /**< Input 0, code 3: SPI1_MOSI      */
    PLAY_PREMUX_IN0_EVENTOUT     = PLAY_PREMUX_ENCODE( PLAY_INPUT_0,  4u ), /**< Input 0, code 4: EVENTOUT       */
    PLAY_PREMUX_IN0_ADC1_AWD2    = PLAY_PREMUX_ENCODE( PLAY_INPUT_0,  5u ), /**< Input 0, code 5: adc1_awd2      */
    PLAY_PREMUX_IN0_LPTIM2_CH2   = PLAY_PREMUX_ENCODE( PLAY_INPUT_0,  6u ), /**< Input 0, code 6: lptim2_ch2     */
    PLAY_PREMUX_IN0_LPTIM1_CH2   = PLAY_PREMUX_ENCODE( PLAY_INPUT_0,  7u ), /**< Input 0, code 7: lptim1_ch2     */
    PLAY_PREMUX_IN1_TIM2_OC3     = PLAY_PREMUX_ENCODE( PLAY_INPUT_1,  1u ), /**< Input 1, code 1: tim2_oc3       */
    PLAY_PREMUX_IN1_TIM3_OC3     = PLAY_PREMUX_ENCODE( PLAY_INPUT_1,  2u ), /**< Input 1, code 2: tim3_oc3       */
    PLAY_PREMUX_IN1_SPI1_SCLK    = PLAY_PREMUX_ENCODE( PLAY_INPUT_1,  3u ), /**< Input 1, code 3: SPI1_SCLK      */
    PLAY_PREMUX_IN1_SPI2_NSS     = PLAY_PREMUX_ENCODE( PLAY_INPUT_1,  4u ), /**< Input 1, code 4: SPI2_NSS       */
    PLAY_PREMUX_IN1_USART1_TX    = PLAY_PREMUX_ENCODE( PLAY_INPUT_1,  5u ), /**< Input 1, code 5: USART1_TX      */
    PLAY_PREMUX_IN1_COMP2_OUT    = PLAY_PREMUX_ENCODE( PLAY_INPUT_1,  6u ), /**< Input 1, code 6: comp2_out      */
    PLAY_PREMUX_IN1_COMP1_OUT    = PLAY_PREMUX_ENCODE( PLAY_INPUT_1,  7u ), /**< Input 1, code 7: comp1_out      */
    PLAY_PREMUX_IN2_TIM2_OC4     = PLAY_PREMUX_ENCODE( PLAY_INPUT_2,  1u ), /**< Input 2, code 1: tim2_oc4       */
    PLAY_PREMUX_IN2_TIM3_OC4     = PLAY_PREMUX_ENCODE( PLAY_INPUT_2,  2u ), /**< Input 2, code 2: tim3_oc4       */
    PLAY_PREMUX_IN2_TIM2_TRGO    = PLAY_PREMUX_ENCODE( PLAY_INPUT_2,  3u ), /**< Input 2, code 3: tim2_trgo      */
    PLAY_PREMUX_IN2_SPI2_MOSI    = PLAY_PREMUX_ENCODE( PLAY_INPUT_2,  4u ), /**< Input 2, code 4: SPI2_MOSI      */
    PLAY_PREMUX_IN2_USART1_CK    = PLAY_PREMUX_ENCODE( PLAY_INPUT_2,  5u ), /**< Input 2, code 5: USART1_CK      */
    PLAY_PREMUX_IN2_RCC_MCO2     = PLAY_PREMUX_ENCODE( PLAY_INPUT_2,  6u ), /**< Input 2, code 6: rcc_mco2       */
    PLAY_PREMUX_IN2_RCC_MCO1     = PLAY_PREMUX_ENCODE( PLAY_INPUT_2,  7u ), /**< Input 2, code 7: rcc_mco1       */
    PLAY_PREMUX_IN3_LPTIM1_CH1   = PLAY_PREMUX_ENCODE( PLAY_INPUT_3,  1u ), /**< Input 3, code 1: lptim1_ch1     */
    PLAY_PREMUX_IN3_LPTIM2_CH1   = PLAY_PREMUX_ENCODE( PLAY_INPUT_3,  2u ), /**< Input 3, code 2: lptim2_ch1     */
    PLAY_PREMUX_IN3_TIM2_OC3     = PLAY_PREMUX_ENCODE( PLAY_INPUT_3,  3u ), /**< Input 3, code 3: tim2_oc3       */
    PLAY_PREMUX_IN3_SPI2_SCLK    = PLAY_PREMUX_ENCODE( PLAY_INPUT_3,  4u ), /**< Input 3, code 4: SPI2_SCLK      */
    PLAY_PREMUX_IN3_NMI          = PLAY_PREMUX_ENCODE( PLAY_INPUT_3,  5u ), /**< Input 3, code 5: NMI            */
    PLAY_PREMUX_IN3_ADC2_AWD1    = PLAY_PREMUX_ENCODE( PLAY_INPUT_3,  6u ), /**< Input 3, code 6: adc2_awd1      */
    PLAY_PREMUX_IN3_ADC1_AWD1    = PLAY_PREMUX_ENCODE( PLAY_INPUT_3,  7u ), /**< Input 3, code 7: adc1_awd1      */
    PLAY_PREMUX_IN4_LPTIM1_CH2   = PLAY_PREMUX_ENCODE( PLAY_INPUT_4,  1u ), /**< Input 4, code 1: lptim1_ch2     */
    PLAY_PREMUX_IN4_LPTIM2_CH2   = PLAY_PREMUX_ENCODE( PLAY_INPUT_4,  2u ), /**< Input 4, code 2: lptim2_ch2     */
    PLAY_PREMUX_IN4_TIM2_OC4     = PLAY_PREMUX_ENCODE( PLAY_INPUT_4,  3u ), /**< Input 4, code 3: tim2_oc4       */
    PLAY_PREMUX_IN4_TIM3_TRGO    = PLAY_PREMUX_ENCODE( PLAY_INPUT_4,  4u ), /**< Input 4, code 4: tim3_trgo      */
    PLAY_PREMUX_IN4_LOCKUP       = PLAY_PREMUX_ENCODE( PLAY_INPUT_4,  5u ), /**< Input 4, code 5: LOCKUP         */
    PLAY_PREMUX_IN4_ADC2_AWD2    = PLAY_PREMUX_ENCODE( PLAY_INPUT_4,  6u ), /**< Input 4, code 6: adc2_awd2      */
    PLAY_PREMUX_IN4_ADC1_AWD2    = PLAY_PREMUX_ENCODE( PLAY_INPUT_4,  7u ), /**< Input 4, code 7: adc1_awd2      */
    PLAY_PREMUX_IN5_COMP1_OUT    = PLAY_PREMUX_ENCODE( PLAY_INPUT_5,  1u ), /**< Input 5, code 1: comp1_out      */
    PLAY_PREMUX_IN5_COMP2_OUT    = PLAY_PREMUX_ENCODE( PLAY_INPUT_5,  2u ), /**< Input 5, code 2: comp2_out      */
    PLAY_PREMUX_IN5_LPTIM1_CH1   = PLAY_PREMUX_ENCODE( PLAY_INPUT_5,  3u ), /**< Input 5, code 3: lptim1_ch1     */
    PLAY_PREMUX_IN5_TIM3_OC3     = PLAY_PREMUX_ENCODE( PLAY_INPUT_5,  4u ), /**< Input 5, code 4: tim3_oc3       */
    PLAY_PREMUX_IN5_SPI1_NSS     = PLAY_PREMUX_ENCODE( PLAY_INPUT_5,  5u ), /**< Input 5, code 5: SPI1_NSS       */
    PLAY_PREMUX_IN5_USART2_TX    = PLAY_PREMUX_ENCODE( PLAY_INPUT_5,  6u ), /**< Input 5, code 6: USART2_TX      */
    PLAY_PREMUX_IN5_USART1_TX    = PLAY_PREMUX_ENCODE( PLAY_INPUT_5,  7u ), /**< Input 5, code 7: USART1_TX      */
    PLAY_PREMUX_IN6_RCC_MCO1     = PLAY_PREMUX_ENCODE( PLAY_INPUT_6,  1u ), /**< Input 6, code 1: rcc_mco1       */
    PLAY_PREMUX_IN6_RCC_MCO2     = PLAY_PREMUX_ENCODE( PLAY_INPUT_6,  2u ), /**< Input 6, code 2: rcc_mco2       */
    PLAY_PREMUX_IN6_LPTIM1_CH2   = PLAY_PREMUX_ENCODE( PLAY_INPUT_6,  3u ), /**< Input 6, code 3: lptim1_ch2     */
    PLAY_PREMUX_IN6_TIM3_OC4     = PLAY_PREMUX_ENCODE( PLAY_INPUT_6,  4u ), /**< Input 6, code 4: tim3_oc4       */
    PLAY_PREMUX_IN6_SPI1_MOSI    = PLAY_PREMUX_ENCODE( PLAY_INPUT_6,  5u ), /**< Input 6, code 5: SPI1_MOSI      */
    PLAY_PREMUX_IN6_USART2_CK    = PLAY_PREMUX_ENCODE( PLAY_INPUT_6,  6u ), /**< Input 6, code 6: USART2_CK      */
    PLAY_PREMUX_IN6_USART1_CK    = PLAY_PREMUX_ENCODE( PLAY_INPUT_6,  7u ), /**< Input 6, code 7: USART1_CK      */
    PLAY_PREMUX_IN7_ADC1_AWD1    = PLAY_PREMUX_ENCODE( PLAY_INPUT_7,  1u ), /**< Input 7, code 1: adc1_awd1      */
    PLAY_PREMUX_IN7_ADC2_AWD1    = PLAY_PREMUX_ENCODE( PLAY_INPUT_7,  2u ), /**< Input 7, code 2: adc2_awd1      */
    PLAY_PREMUX_IN7_COMP1_OUT    = PLAY_PREMUX_ENCODE( PLAY_INPUT_7,  3u ), /**< Input 7, code 3: comp1_out      */
    PLAY_PREMUX_IN7_LPTIM2_CH1   = PLAY_PREMUX_ENCODE( PLAY_INPUT_7,  4u ), /**< Input 7, code 4: lptim2_ch1     */
    PLAY_PREMUX_IN7_SPI1_SCLK    = PLAY_PREMUX_ENCODE( PLAY_INPUT_7,  5u ), /**< Input 7, code 5: SPI1_SCLK      */
    PLAY_PREMUX_IN7_ZERO         = PLAY_PREMUX_ENCODE( PLAY_INPUT_7,  6u ), /**< Input 7, code 6: constant 0     */
    PLAY_PREMUX_IN7_NMI          = PLAY_PREMUX_ENCODE( PLAY_INPUT_7,  7u ), /**< Input 7, code 7: NMI            */
    PLAY_PREMUX_IN8_ADC1_AWD2    = PLAY_PREMUX_ENCODE( PLAY_INPUT_8,  1u ), /**< Input 8, code 1: adc1_awd2      */
    PLAY_PREMUX_IN8_ADC2_AWD2    = PLAY_PREMUX_ENCODE( PLAY_INPUT_8,  2u ), /**< Input 8, code 2: adc2_awd2      */
    PLAY_PREMUX_IN8_RCC_MCO1     = PLAY_PREMUX_ENCODE( PLAY_INPUT_8,  3u ), /**< Input 8, code 3: rcc_mco1       */
    PLAY_PREMUX_IN8_LPTIM2_CH2   = PLAY_PREMUX_ENCODE( PLAY_INPUT_8,  4u ), /**< Input 8, code 4: lptim2_ch2     */
    PLAY_PREMUX_IN8_TIM2_TRGO    = PLAY_PREMUX_ENCODE( PLAY_INPUT_8,  5u ), /**< Input 8, code 5: tim2_trgo      */
    PLAY_PREMUX_IN8_EVENTOUT     = PLAY_PREMUX_ENCODE( PLAY_INPUT_8,  6u ), /**< Input 8, code 6: EVENTOUT       */
    PLAY_PREMUX_IN8_LOCKUP       = PLAY_PREMUX_ENCODE( PLAY_INPUT_8,  7u ), /**< Input 8, code 7: LOCKUP         */
    PLAY_PREMUX_IN9_USART1_TX    = PLAY_PREMUX_ENCODE( PLAY_INPUT_9,  1u ), /**< Input 9, code 1: USART1_TX      */
    PLAY_PREMUX_IN9_USART2_TX    = PLAY_PREMUX_ENCODE( PLAY_INPUT_9,  2u ), /**< Input 9, code 2: USART2_TX      */
    PLAY_PREMUX_IN9_ADC1_AWD1    = PLAY_PREMUX_ENCODE( PLAY_INPUT_9,  3u ), /**< Input 9, code 3: adc1_awd1      */
    PLAY_PREMUX_IN9_COMP2_OUT    = PLAY_PREMUX_ENCODE( PLAY_INPUT_9,  4u ), /**< Input 9, code 4: comp2_out      */
    PLAY_PREMUX_IN9_TIM2_OC3     = PLAY_PREMUX_ENCODE( PLAY_INPUT_9,  5u ), /**< Input 9, code 5: tim2_oc3       */
    PLAY_PREMUX_IN9_SPI2_NSS     = PLAY_PREMUX_ENCODE( PLAY_INPUT_9,  6u ), /**< Input 9, code 6: SPI2_NSS       */
    PLAY_PREMUX_IN9_SPI1_NSS     = PLAY_PREMUX_ENCODE( PLAY_INPUT_9,  7u ), /**< Input 9, code 7: SPI1_NSS       */
    PLAY_PREMUX_IN10_USART1_CK   = PLAY_PREMUX_ENCODE( PLAY_INPUT_10, 1u ), /**< Input 10, code 1: USART1_CK     */
    PLAY_PREMUX_IN10_USART2_CK   = PLAY_PREMUX_ENCODE( PLAY_INPUT_10, 2u ), /**< Input 10, code 2: USART2_CK     */
    PLAY_PREMUX_IN10_ADC1_AWD2   = PLAY_PREMUX_ENCODE( PLAY_INPUT_10, 3u ), /**< Input 10, code 3: adc1_awd2     */
    PLAY_PREMUX_IN10_RCC_MCO2    = PLAY_PREMUX_ENCODE( PLAY_INPUT_10, 4u ), /**< Input 10, code 4: rcc_mco2      */
    PLAY_PREMUX_IN10_TIM2_OC4    = PLAY_PREMUX_ENCODE( PLAY_INPUT_10, 5u ), /**< Input 10, code 5: tim2_oc4      */
    PLAY_PREMUX_IN10_SPI2_MOSI   = PLAY_PREMUX_ENCODE( PLAY_INPUT_10, 6u ), /**< Input 10, code 6: SPI2_MOSI     */
    PLAY_PREMUX_IN10_SPI1_MOSI   = PLAY_PREMUX_ENCODE( PLAY_INPUT_10, 7u ), /**< Input 10, code 7: SPI1_MOSI     */
    PLAY_PREMUX_IN11_NMI         = PLAY_PREMUX_ENCODE( PLAY_INPUT_11, 1u ), /**< Input 11, code 1: NMI           */
    PLAY_PREMUX_IN11_ZERO        = PLAY_PREMUX_ENCODE( PLAY_INPUT_11, 2u ), /**< Input 11, code 2: constant 0    */
    PLAY_PREMUX_IN11_USART1_TX   = PLAY_PREMUX_ENCODE( PLAY_INPUT_11, 3u ), /**< Input 11, code 3: USART1_TX     */
    PLAY_PREMUX_IN11_ADC2_AWD1   = PLAY_PREMUX_ENCODE( PLAY_INPUT_11, 4u ), /**< Input 11, code 4: adc2_awd1     */
    PLAY_PREMUX_IN11_LPTIM1_CH1  = PLAY_PREMUX_ENCODE( PLAY_INPUT_11, 5u ), /**< Input 11, code 5: lptim1_ch1    */
    PLAY_PREMUX_IN11_SPI2_SCLK   = PLAY_PREMUX_ENCODE( PLAY_INPUT_11, 6u ), /**< Input 11, code 6: SPI2_SCLK     */
    PLAY_PREMUX_IN11_SPI1_SCLK   = PLAY_PREMUX_ENCODE( PLAY_INPUT_11, 7u ), /**< Input 11, code 7: SPI1_SCLK     */
    PLAY_PREMUX_IN12_LOCKUP      = PLAY_PREMUX_ENCODE( PLAY_INPUT_12, 1u ), /**< Input 12, code 1: LOCKUP        */
    PLAY_PREMUX_IN12_EVENTOUT    = PLAY_PREMUX_ENCODE( PLAY_INPUT_12, 2u ), /**< Input 12, code 2: EVENTOUT      */
    PLAY_PREMUX_IN12_USART1_CK   = PLAY_PREMUX_ENCODE( PLAY_INPUT_12, 3u ), /**< Input 12, code 3: USART1_CK     */
    PLAY_PREMUX_IN12_ADC2_AWD2   = PLAY_PREMUX_ENCODE( PLAY_INPUT_12, 4u ), /**< Input 12, code 4: adc2_awd2     */
    PLAY_PREMUX_IN12_LPTIM1_CH2  = PLAY_PREMUX_ENCODE( PLAY_INPUT_12, 5u ), /**< Input 12, code 5: lptim1_ch2    */
    PLAY_PREMUX_IN12_TIM3_TRGO   = PLAY_PREMUX_ENCODE( PLAY_INPUT_12, 6u ), /**< Input 12, code 6: tim3_trgo     */
    PLAY_PREMUX_IN12_TIM2_TRGO   = PLAY_PREMUX_ENCODE( PLAY_INPUT_12, 7u ), /**< Input 12, code 7: tim2_trgo     */
    PLAY_PREMUX_IN13_SPI1_NSS    = PLAY_PREMUX_ENCODE( PLAY_INPUT_13, 1u ), /**< Input 13, code 1: SPI1_NSS      */
    PLAY_PREMUX_IN13_SPI2_NSS    = PLAY_PREMUX_ENCODE( PLAY_INPUT_13, 2u ), /**< Input 13, code 2: SPI2_NSS      */
    PLAY_PREMUX_IN13_NMI         = PLAY_PREMUX_ENCODE( PLAY_INPUT_13, 3u ), /**< Input 13, code 3: NMI           */
    PLAY_PREMUX_IN13_USART2_TX   = PLAY_PREMUX_ENCODE( PLAY_INPUT_13, 4u ), /**< Input 13, code 4: USART2_TX     */
    PLAY_PREMUX_IN13_COMP1_OUT   = PLAY_PREMUX_ENCODE( PLAY_INPUT_13, 5u ), /**< Input 13, code 5: comp1_out     */
    PLAY_PREMUX_IN13_TIM3_OC3    = PLAY_PREMUX_ENCODE( PLAY_INPUT_13, 6u ), /**< Input 13, code 6: tim3_oc3      */
    PLAY_PREMUX_IN13_TIM2_OC3    = PLAY_PREMUX_ENCODE( PLAY_INPUT_13, 7u ), /**< Input 13, code 7: tim2_oc3      */
    PLAY_PREMUX_IN14_SPI1_MOSI   = PLAY_PREMUX_ENCODE( PLAY_INPUT_14, 1u ), /**< Input 14, code 1: SPI1_MOSI     */
    PLAY_PREMUX_IN14_SPI2_MOSI   = PLAY_PREMUX_ENCODE( PLAY_INPUT_14, 2u ), /**< Input 14, code 2: SPI2_MOSI     */
    PLAY_PREMUX_IN14_LOCKUP      = PLAY_PREMUX_ENCODE( PLAY_INPUT_14, 3u ), /**< Input 14, code 3: LOCKUP        */
    PLAY_PREMUX_IN14_USART2_CK   = PLAY_PREMUX_ENCODE( PLAY_INPUT_14, 4u ), /**< Input 14, code 4: USART2_CK     */
    PLAY_PREMUX_IN14_RCC_MCO1    = PLAY_PREMUX_ENCODE( PLAY_INPUT_14, 5u ), /**< Input 14, code 5: rcc_mco1      */
    PLAY_PREMUX_IN14_TIM3_OC4    = PLAY_PREMUX_ENCODE( PLAY_INPUT_14, 6u ), /**< Input 14, code 6: tim3_oc4      */
    PLAY_PREMUX_IN14_TIM2_OC4    = PLAY_PREMUX_ENCODE( PLAY_INPUT_14, 7u ), /**< Input 14, code 7: tim2_oc4      */
    PLAY_PREMUX_IN15_SPI1_SCLK   = PLAY_PREMUX_ENCODE( PLAY_INPUT_15, 1u ), /**< Input 15, code 1: SPI1_SCLK     */
    PLAY_PREMUX_IN15_SPI2_SCLK   = PLAY_PREMUX_ENCODE( PLAY_INPUT_15, 2u ), /**< Input 15, code 2: SPI2_SCLK     */
    PLAY_PREMUX_IN15_SPI1_NSS    = PLAY_PREMUX_ENCODE( PLAY_INPUT_15, 3u ), /**< Input 15, code 3: SPI1_NSS      */
    PLAY_PREMUX_IN15_ZERO        = PLAY_PREMUX_ENCODE( PLAY_INPUT_15, 4u ), /**< Input 15, code 4: constant 0    */
    PLAY_PREMUX_IN15_ADC1_AWD1   = PLAY_PREMUX_ENCODE( PLAY_INPUT_15, 5u ), /**< Input 15, code 5: adc1_awd1     */
    PLAY_PREMUX_IN15_LPTIM2_CH1  = PLAY_PREMUX_ENCODE( PLAY_INPUT_15, 6u ), /**< Input 15, code 6: lptim2_ch1    */
    PLAY_PREMUX_IN15_LPTIM1_CH1  = PLAY_PREMUX_ENCODE( PLAY_INPUT_15, 7u ), /**< Input 15, code 7: lptim1_ch1    */
    PLAY_PREMUX_CNT              = PLAY_PREMUX_ENCODE( PLAY_INPUT_CNT, 0u ) /**< Count of the encoded selections */
}   play_Premux_t;

/** \brief Edge detection of an array input */
typedef enum
{
    PLAY_EDGE_DETECT_NONE = 0u, /**< Edge detection is bypassed                                  */
    PLAY_EDGE_DETECT_RISING,    /**< Rising edge becomes a pulse of one play clock cycle         */
    PLAY_EDGE_DETECT_FALLING,   /**< Falling edge becomes a pulse of one play clock cycle        */
    PLAY_EDGE_DETECT_BOTH,      /**< Both edges become a pulse of one play clock cycle each      */
    PLAY_EDGE_DETECT_CNT        /**< Count of the edge detection modes                           */
}   play_EdgeDetect_t;

/** \brief Edge of an element output that sets its flag */
typedef enum
{
    PLAY_FLAG_EDGE_FALLING = 0u, /**< Flag is set by a falling edge of the output */
    PLAY_FLAG_EDGE_RISING,       /**< Flag is set by a rising edge of the output  */
    PLAY_FLAG_EDGE_CNT           /**< Count of the flag edges                     */
}   play_FlagEdge_t;

/** \brief Flags of the array, one flag per direct and per registered output of an element */
typedef enum
{
    PLAY_FLAG_DIRECT_0 = 0u, /**< Flag of the direct output of the element 0      */
    PLAY_FLAG_DIRECT_1,      /**< Flag of the direct output of the element 1      */
    PLAY_FLAG_DIRECT_2,      /**< Flag of the direct output of the element 2      */
    PLAY_FLAG_DIRECT_3,      /**< Flag of the direct output of the element 3      */
    PLAY_FLAG_DIRECT_4,      /**< Flag of the direct output of the element 4      */
    PLAY_FLAG_DIRECT_5,      /**< Flag of the direct output of the element 5      */
    PLAY_FLAG_DIRECT_6,      /**< Flag of the direct output of the element 6      */
    PLAY_FLAG_DIRECT_7,      /**< Flag of the direct output of the element 7      */
    PLAY_FLAG_DIRECT_8,      /**< Flag of the direct output of the element 8      */
    PLAY_FLAG_DIRECT_9,      /**< Flag of the direct output of the element 9      */
    PLAY_FLAG_DIRECT_10,     /**< Flag of the direct output of the element 10     */
    PLAY_FLAG_DIRECT_11,     /**< Flag of the direct output of the element 11     */
    PLAY_FLAG_DIRECT_12,     /**< Flag of the direct output of the element 12     */
    PLAY_FLAG_DIRECT_13,     /**< Flag of the direct output of the element 13     */
    PLAY_FLAG_DIRECT_14,     /**< Flag of the direct output of the element 14     */
    PLAY_FLAG_DIRECT_15,     /**< Flag of the direct output of the element 15     */
    PLAY_FLAG_REGISTERED_0,  /**< Flag of the registered output of the element 0  */
    PLAY_FLAG_REGISTERED_1,  /**< Flag of the registered output of the element 1  */
    PLAY_FLAG_REGISTERED_2,  /**< Flag of the registered output of the element 2  */
    PLAY_FLAG_REGISTERED_3,  /**< Flag of the registered output of the element 3  */
    PLAY_FLAG_REGISTERED_4,  /**< Flag of the registered output of the element 4  */
    PLAY_FLAG_REGISTERED_5,  /**< Flag of the registered output of the element 5  */
    PLAY_FLAG_REGISTERED_6,  /**< Flag of the registered output of the element 6  */
    PLAY_FLAG_REGISTERED_7,  /**< Flag of the registered output of the element 7  */
    PLAY_FLAG_REGISTERED_8,  /**< Flag of the registered output of the element 8  */
    PLAY_FLAG_REGISTERED_9,  /**< Flag of the registered output of the element 9  */
    PLAY_FLAG_REGISTERED_10, /**< Flag of the registered output of the element 10 */
    PLAY_FLAG_REGISTERED_11, /**< Flag of the registered output of the element 11 */
    PLAY_FLAG_REGISTERED_12, /**< Flag of the registered output of the element 12 */
    PLAY_FLAG_REGISTERED_13, /**< Flag of the registered output of the element 13 */
    PLAY_FLAG_REGISTERED_14, /**< Flag of the registered output of the element 14 */
    PLAY_FLAG_REGISTERED_15, /**< Flag of the registered output of the element 15 */
    PLAY_FLAG_ID_CNT         /**< Count of available flags                        */
}   play_FlagId_t;

/** \brief Callback signature invoked by the PLAY interrupt for every flag that is set and enabled */
typedef void (*play_FlagCallback_t)( play_FlagId_t flagId );

/** \brief Configuration of a logic element */
typedef struct
{
    play_Lut_t         Lut;                              /**< Truth table                                  */
    play_Source_t      Input[ PLAY_ELEMENT_INPUT_CNT ];  /**< Sources of the four inputs of the table      */
    play_ClockEnable_t ClockEnable;                      /**< Clock enable of the register of the element  */
}   play_Element_t;

/** \brief Conditioning of an array input: the pre-multiplexer, the glitch filter and the edge detection */
typedef struct
{
    play_Premux_t      Premux;      /**< Signal connected to the input                            */
    play_FilterWidth_t FilterWidth; /**< Minimum pulse width in play clock cycles, 0 = no filter  */
    play_EdgeDetect_t  EdgeDetect;  /**< Edge detection of the input                              */
}   play_Input_t;

/** \brief Configuration of a flag */
typedef struct
{
    play_FlagEdge_t      Edge;      /**< Edge of the output that sets the flag */
    play_FunctionState_t IrqEnable; /**< Interrupt request when the flag is set */
}   play_FlagConfig_t;

/** \brief Configuration of the module, passed to \ref Play_Init and \ref Play_Set_Config */
typedef struct
{
    play_ClkSource_t    ClkSource;                         /**< Kernel clock source (\ref Play_Init only)           */
    play_IrqPrio_t      IrqPriority;                       /**< Interrupt priority (\ref Play_Init only)            */
    play_FlagCallback_t FlagCallback;                      /**< Flag callback or PLAY_NULL_PTR (\ref Play_Init only) */
    play_Element_t      Element[ PLAY_ELEMENT_CNT ];       /**< Logic elements                                      */
    play_Input_t        Input[ PLAY_INPUT_CNT ];           /**< Conditioning of the array inputs                    */
    play_OutputSource_t Output[ PLAY_OUTPUT_CNT ];         /**< Source of the array outputs                         */
    play_FlagConfig_t   Flag[ PLAY_FLAG_ID_CNT ];          /**< Flags                                               */
}   play_Config_t;

/* --------------------------- Pin configuration lists ----------------------- */

/**
 * \brief List of pins usable as the PLAY IN signals (STM32CubeMX database, pins existing only on
 *        some lines are guarded by the CMSIS device line)
 */
typedef enum
{
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN0_PIN_PC0 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_C, GPIO_PIN_ID_0, GPIO_ALT_FUNC_14 ), /**< IN0 pin PC0 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN0_PIN_PC10 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_C, GPIO_PIN_ID_10, GPIO_ALT_FUNC_14 ), /**< IN0 pin PC10 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN0_PIN_PC11 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_C, GPIO_PIN_ID_11, GPIO_ALT_FUNC_14 ), /**< IN0 pin PC11 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN0_PIN_PF0 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_F, GPIO_PIN_ID_0, GPIO_ALT_FUNC_14 ), /**< IN0 pin PF0 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN1_PIN_PB8 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_B, GPIO_PIN_ID_8, GPIO_ALT_FUNC_14 ), /**< IN1 pin PB8 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN1_PIN_PD0 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_0, GPIO_ALT_FUNC_14 ), /**< IN1 pin PD0 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN1_PIN_PD14 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_14, GPIO_ALT_FUNC_14 ), /**< IN1 pin PD14 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN1_PIN_PF1 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_F, GPIO_PIN_ID_1, GPIO_ALT_FUNC_14 ), /**< IN1 pin PF1 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN2_PIN_PD3 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_3, GPIO_ALT_FUNC_14 ), /**< IN2 pin PD3 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN2_PIN_PE7 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_7, GPIO_ALT_FUNC_14 ), /**< IN2 pin PE7 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN2_PIN_PF2 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_F, GPIO_PIN_ID_2, GPIO_ALT_FUNC_14 ), /**< IN2 pin PF2 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN2_PIN_PF11 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_F, GPIO_PIN_ID_11, GPIO_ALT_FUNC_14 ), /**< IN2 pin PF11 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN3_PIN_PC9 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_C, GPIO_PIN_ID_9, GPIO_ALT_FUNC_14 ), /**< IN3 pin PC9 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN3_PIN_PD5 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_5, GPIO_ALT_FUNC_14 ), /**< IN3 pin PD5 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN3_PIN_PD9 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_9, GPIO_ALT_FUNC_14 ), /**< IN3 pin PD9 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN3_PIN_PG1 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_G, GPIO_PIN_ID_1, GPIO_ALT_FUNC_14 ), /**< IN3 pin PG1 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN4_PIN_PA9 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_A, GPIO_PIN_ID_9, GPIO_ALT_FUNC_14 ), /**< IN4 pin PA9 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN4_PIN_PD8 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_8, GPIO_ALT_FUNC_14 ), /**< IN4 pin PD8 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_IN4_PIN_PJ0 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_J, GPIO_PIN_ID_0, GPIO_ALT_FUNC_14 ), /**< IN4 pin PJ0 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN5_PIN_PD10 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_10, GPIO_ALT_FUNC_14 ), /**< IN5 pin PD10 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN5_PIN_PG5 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_G, GPIO_PIN_ID_5, GPIO_ALT_FUNC_14 ), /**< IN5 pin PG5 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_IN5_PIN_PJ2 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_J, GPIO_PIN_ID_2, GPIO_ALT_FUNC_14 ), /**< IN5 pin PJ2 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN6_PIN_PA3 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_A, GPIO_PIN_ID_3, GPIO_ALT_FUNC_14 ), /**< IN6 pin PA3 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN6_PIN_PD12 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_12, GPIO_ALT_FUNC_14 ), /**< IN6 pin PD12 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_IN6_PIN_PJ5 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_J, GPIO_PIN_ID_5, GPIO_ALT_FUNC_14 ), /**< IN6 pin PJ5 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN7_PIN_PD2 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_2, GPIO_ALT_FUNC_14 ), /**< IN7 pin PD2 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN7_PIN_PD15 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_15, GPIO_ALT_FUNC_14 ), /**< IN7 pin PD15 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN7_PIN_PE3 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_3, GPIO_ALT_FUNC_14 ), /**< IN7 pin PE3 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_IN7_PIN_PJ7 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_J, GPIO_PIN_ID_7, GPIO_ALT_FUNC_14 ), /**< IN7 pin PJ7 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN8_PIN_PB2 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_B, GPIO_PIN_ID_2, GPIO_ALT_FUNC_14 ), /**< IN8 pin PB2 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN8_PIN_PE1 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_1, GPIO_ALT_FUNC_14 ), /**< IN8 pin PE1 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN8_PIN_PG3 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_G, GPIO_PIN_ID_3, GPIO_ALT_FUNC_14 ), /**< IN8 pin PG3 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_IN8_PIN_PK0 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_K, GPIO_PIN_ID_0, GPIO_ALT_FUNC_14 ), /**< IN8 pin PK0 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN9_PIN_PC6 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_C, GPIO_PIN_ID_6, GPIO_ALT_FUNC_14 ), /**< IN9 pin PC6 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN9_PIN_PE3 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_3, GPIO_ALT_FUNC_14 ), /**< IN9 pin PE3 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_IN9_PIN_PK2 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_K, GPIO_PIN_ID_2, GPIO_ALT_FUNC_14 ), /**< IN9 pin PK2 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN10_PIN_PD3 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_3, GPIO_ALT_FUNC_14 ), /**< IN10 pin PD3 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN10_PIN_PE5 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_5, GPIO_ALT_FUNC_14 ), /**< IN10 pin PE5 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_IN10_PIN_PK3 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_K, GPIO_PIN_ID_3, GPIO_ALT_FUNC_14 ), /**< IN10 pin PK3 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN11_PIN_PE7 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_7, GPIO_ALT_FUNC_14 ), /**< IN11 pin PE7 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN11_PIN_PF13 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_F, GPIO_PIN_ID_13, GPIO_ALT_FUNC_14 ), /**< IN11 pin PF13 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_IN11_PIN_PK5 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_K, GPIO_PIN_ID_5, GPIO_ALT_FUNC_14 ), /**< IN11 pin PK5 */
#endif
#if defined(PLAY1)
    PLAY_IN12_PIN_PE9 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_9, GPIO_ALT_FUNC_14 ), /**< IN12 pin PE9 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_IN12_PIN_PK6 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_K, GPIO_PIN_ID_6, GPIO_ALT_FUNC_14 ), /**< IN12 pin PK6 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN13_PIN_PC3 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_C, GPIO_PIN_ID_3, GPIO_ALT_FUNC_14 ), /**< IN13 pin PC3 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN13_PIN_PE11 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_11, GPIO_ALT_FUNC_14 ), /**< IN13 pin PE11 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_IN13_PIN_PK8 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_K, GPIO_PIN_ID_8, GPIO_ALT_FUNC_14 ), /**< IN13 pin PK8 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN14_PIN_PE6 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_6, GPIO_ALT_FUNC_14 ), /**< IN14 pin PE6 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN14_PIN_PE13 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_13, GPIO_ALT_FUNC_14 ), /**< IN14 pin PE13 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_IN14_PIN_PK9 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_K, GPIO_PIN_ID_9, GPIO_ALT_FUNC_14 ), /**< IN14 pin PK9 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_IN15_PIN_PB11 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_B, GPIO_PIN_ID_11, GPIO_ALT_FUNC_14 ), /**< IN15 pin PB11 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_IN15_PIN_PE11 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_11, GPIO_ALT_FUNC_14 ), /**< IN15 pin PE11 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_IN15_PIN_PK10 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_K, GPIO_PIN_ID_10, GPIO_ALT_FUNC_14 ), /**< IN15 pin PK10 */
#endif
    PLAY_IN_PIN_UNUSED = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_CNT, GPIO_PIN_ID_CNT, GPIO_ALT_FUNC_CNT ) /**< No pin assigned */
}   play_InputPin_t;


/**
 * \brief List of pins usable as the PLAY OUT signals (STM32CubeMX database, pins existing only on
 *        some lines are guarded by the CMSIS device line)
 */
typedef enum
{
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT0_PIN_PC12 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_C, GPIO_PIN_ID_12, GPIO_ALT_FUNC_14 ), /**< OUT0 pin PC12 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT0_PIN_PD11 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_11, GPIO_ALT_FUNC_14 ), /**< OUT0 pin PD11 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT0_PIN_PF3 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_F, GPIO_PIN_ID_3, GPIO_ALT_FUNC_14 ), /**< OUT0 pin PF3 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT1_PIN_PD1 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_1, GPIO_ALT_FUNC_14 ), /**< OUT1 pin PD1 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT1_PIN_PD12 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_12, GPIO_ALT_FUNC_14 ), /**< OUT1 pin PD12 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT1_PIN_PF4 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_F, GPIO_PIN_ID_4, GPIO_ALT_FUNC_14 ), /**< OUT1 pin PF4 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT1_PIN_PF8 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_F, GPIO_PIN_ID_8, GPIO_ALT_FUNC_14 ), /**< OUT1 pin PF8 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT2_PIN_PB14 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_B, GPIO_PIN_ID_14, GPIO_ALT_FUNC_14 ), /**< OUT2 pin PB14 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT2_PIN_PD4 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_4, GPIO_ALT_FUNC_14 ), /**< OUT2 pin PD4 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT2_PIN_PH2 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_H, GPIO_PIN_ID_2, GPIO_ALT_FUNC_14 ), /**< OUT2 pin PH2 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT3_PIN_PC2 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_C, GPIO_PIN_ID_2, GPIO_ALT_FUNC_14 ), /**< OUT3 pin PC2 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT3_PIN_PD6 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_6, GPIO_ALT_FUNC_14 ), /**< OUT3 pin PD6 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT3_PIN_PH3 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_H, GPIO_PIN_ID_3, GPIO_ALT_FUNC_14 ), /**< OUT3 pin PH3 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT4_PIN_PC4 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_C, GPIO_PIN_ID_4, GPIO_ALT_FUNC_14 ), /**< OUT4 pin PC4 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT4_PIN_PD9 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_9, GPIO_ALT_FUNC_14 ), /**< OUT4 pin PD9 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT4_PIN_PJ1 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_J, GPIO_PIN_ID_1, GPIO_ALT_FUNC_14 ), /**< OUT4 pin PJ1 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT5_PIN_PB1 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_B, GPIO_PIN_ID_1, GPIO_ALT_FUNC_14 ), /**< OUT5 pin PB1 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT5_PIN_PC8 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_C, GPIO_PIN_ID_8, GPIO_ALT_FUNC_14 ), /**< OUT5 pin PC8 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT5_PIN_PD11 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_11, GPIO_ALT_FUNC_14 ), /**< OUT5 pin PD11 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT5_PIN_PJ6 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_J, GPIO_PIN_ID_6, GPIO_ALT_FUNC_14 ), /**< OUT5 pin PJ6 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT6_PIN_PD14 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_14, GPIO_ALT_FUNC_14 ), /**< OUT6 pin PD14 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT6_PIN_PE14 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_14, GPIO_ALT_FUNC_14 ), /**< OUT6 pin PE14 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT6_PIN_PK1 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_K, GPIO_PIN_ID_1, GPIO_ALT_FUNC_14 ), /**< OUT6 pin PK1 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT7_PIN_PE0 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_0, GPIO_ALT_FUNC_14 ), /**< OUT7 pin PE0 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT7_PIN_PE4 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_4, GPIO_ALT_FUNC_14 ), /**< OUT7 pin PE4 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT7_PIN_PE8 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_8, GPIO_ALT_FUNC_14 ), /**< OUT7 pin PE8 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT7_PIN_PK4 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_K, GPIO_PIN_ID_4, GPIO_ALT_FUNC_14 ), /**< OUT7 pin PK4 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT8_PIN_PE2 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_2, GPIO_ALT_FUNC_14 ), /**< OUT8 pin PE2 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT8_PIN_PE5 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_5, GPIO_ALT_FUNC_14 ), /**< OUT8 pin PE5 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT8_PIN_PE10 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_10, GPIO_ALT_FUNC_14 ), /**< OUT8 pin PE10 */
#endif
#if defined(STM32H5E5xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT8_PIN_PK7 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_K, GPIO_PIN_ID_7, GPIO_ALT_FUNC_14 ), /**< OUT8 pin PK7 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT9_PIN_PE4 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_4, GPIO_ALT_FUNC_14 ), /**< OUT9 pin PE4 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT9_PIN_PE15 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_15, GPIO_ALT_FUNC_14 ), /**< OUT9 pin PE15 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT9_PIN_PG5 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_G, GPIO_PIN_ID_5, GPIO_ALT_FUNC_14 ), /**< OUT9 pin PG5 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT10_PIN_PE6 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_6, GPIO_ALT_FUNC_14 ), /**< OUT10 pin PE6 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT10_PIN_PE12 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_12, GPIO_ALT_FUNC_14 ), /**< OUT10 pin PE12 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT10_PIN_PG6 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_G, GPIO_PIN_ID_6, GPIO_ALT_FUNC_14 ), /**< OUT10 pin PG6 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT11_PIN_PE8 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_8, GPIO_ALT_FUNC_14 ), /**< OUT11 pin PE8 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT11_PIN_PE13 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_13, GPIO_ALT_FUNC_14 ), /**< OUT11 pin PE13 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT11_PIN_PH6 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_H, GPIO_PIN_ID_6, GPIO_ALT_FUNC_14 ), /**< OUT11 pin PH6 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT12_PIN_PA4 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_A, GPIO_PIN_ID_4, GPIO_ALT_FUNC_14 ), /**< OUT12 pin PA4 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT12_PIN_PE10 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_10, GPIO_ALT_FUNC_14 ), /**< OUT12 pin PE10 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT12_PIN_PH7 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_H, GPIO_PIN_ID_7, GPIO_ALT_FUNC_14 ), /**< OUT12 pin PH7 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT13_PIN_PD13 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_13, GPIO_ALT_FUNC_14 ), /**< OUT13 pin PD13 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT13_PIN_PE12 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_12, GPIO_ALT_FUNC_14 ), /**< OUT13 pin PE12 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT13_PIN_PH10 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_H, GPIO_PIN_ID_10, GPIO_ALT_FUNC_14 ), /**< OUT13 pin PH10 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT14_PIN_PD15 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_D, GPIO_PIN_ID_15, GPIO_ALT_FUNC_14 ), /**< OUT14 pin PD15 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT14_PIN_PE14 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_14, GPIO_ALT_FUNC_14 ), /**< OUT14 pin PE14 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT14_PIN_PH11 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_H, GPIO_PIN_ID_11, GPIO_ALT_FUNC_14 ), /**< OUT14 pin PH11 */
#endif
#if defined(STM32H543xx) || \
    defined(STM32H553xx)
    PLAY_OUT15_PIN_PE2 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_2, GPIO_ALT_FUNC_14 ), /**< OUT15 pin PE2 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT15_PIN_PE15 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_E, GPIO_PIN_ID_15, GPIO_ALT_FUNC_14 ), /**< OUT15 pin PE15 */
#endif
#if defined(STM32H5E4xx) || \
    defined(STM32H5E5xx) || \
    defined(STM32H5F4xx) || \
    defined(STM32H5F5xx)
    PLAY_OUT15_PIN_PH12 = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_H, GPIO_PIN_ID_12, GPIO_ALT_FUNC_14 ), /**< OUT15 pin PH12 */
#endif
    PLAY_OUT_PIN_UNUSED = PLAY_PIN_BIT_MASK_ENCODE( GPIO_PORT_CNT, GPIO_PIN_ID_CNT, GPIO_ALT_FUNC_CNT ) /**< No pin assigned */
}   play_OutputPin_t;


#endif /* PLAY_PLAY_TYPES_H */
