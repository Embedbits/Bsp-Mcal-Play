# PLAY Peripheral Driver

This module provides an abstraction layer for the **programmable logic array** (`PLAY`) of STM32 MCUs: a small array of the **glitch-free
logic elements** - each a 4-input look-up table with an optional register - with the configurable input and output interconnects,
the synchronization and filtering of the inputs, the software controlled inputs and the flags with the interrupts. It lets the application
build a piece of **custom glue logic in the hardware** (a state machine, a gating of signals, a pulse stretcher, a debouncer, an encoder decoder) that works without the CPU, in the
low-power modes and with a deterministic nanosecond timing. It is a low-level MCAL module: it owns the PLAY hardware, the application and the
other modules never touch the registers.

The public interface (`Play_Port.h`, `Play_Types.h`) is **identical for all supported families**. The implementation
for a family lives in its own branch (`Dev/<Family>` for development, `Releases/<Family>` for the released versions), so
a module or an application written against the interface does not change when the MCU family changes.

This README is the landing page and the **specification of the interface** (master). The family branches contain their
own README with everything that is specific to the family: the instances of the device, their settings and the status of
the implementation.

> **Status: implementation (branch `Dev/STM32H5`).** The STM32H5 family is implemented (STM32H5E4 / H5E5 / H5F4 / H5F5; the
> STM32H543 / H553 are only compiled, they are not officially released). The interface of this README is
> implemented with the deviations listed in the section *STM32H5 implementation* below. On the lines without the PLAY
> peripheral every function checks `defined(PLAY1)` and returns `PLAY_REQUEST_ERROR`. Unit tests run (host, Unity/CMock/RegMem)
> on the 12 STM32H5 lines; integration tests are compiled and linked, they were **not** run on hardware (no board of the
> integration test agent has the PLAY).

---

## Intent and purpose

- Between the peripherals of a microcontroller there is always a little logic missing: *"start the ADC when the timer output is high **and** the input is low"*, *"stretch this pulse to
  10 us"*, *"generate the break when either comparator fires and stay latched until the software releases"*, *"decode the three Hall sensors to the commutation state"*. A software ISR
  does this with a jitter of microseconds and wakes the CPU; an external CPLD costs a component. The PLAY has **16 logic elements** whose inputs can be connected to the pins, to the
  peripheral signals of the chip (timer outputs, comparator outputs ...) and to the outputs of the other elements, and whose outputs can be routed to the pins and the peripheral trigger
  inputs.
- A logic element is described by the **truth table** (16 bits for the 4 inputs) and by the choice whether the output goes through a register (the flip-flop clocked by a selected
  clock). The module takes the whole array as one constant description (`play_Config_t`: the elements, the input interconnect, the output interconnect, the input filters) and applies it in the right
  order - the elements are configured **disabled**, then the interconnect, then the array is enabled - so that no glitch reaches the outputs while it is being loaded.
- The module also helps to *write* the truth tables: it provides named constants for the common functions (`PLAY_LUT_AND2`, `PLAY_LUT_OR2`, `PLAY_LUT_XOR2`, `PLAY_LUT_MUX` ...) and
  documents the bit order of the table, so that the logic is readable in the source.
- The module hides the differences between the families: the number of the elements, the signal lists of the interconnects and the clock sources differ, the interface stays the same.

What the module is **not**: it is not a logic synthesis tool (the truth tables are given), and it does not simulate the logic (the unit tests evaluate the tables on the host).

---

## Concept

| Item | Meaning |
|---|---|
| **Element** (`play_ElementId_t`) | One of the logic elements `PLAY_ELEMENT_0` ... `_15`. |
| **Truth table** | A 16-bit value: bit `n` is the output for the input combination `n` (the four inputs in the order of the documentation). |
| **Register option** | The output is combinational or registered (`PLAY_OUTPUT_COMBINATIONAL` / `PLAY_OUTPUT_REGISTERED`) with the clock of the register. |
| **Input interconnect** | For every element input: a source from `play_Source_t` - a pin (`PLAY_SRC_PIN_IN0`...), a peripheral signal of the device, the output of an element, a constant, a software controlled bit. |
| **Output interconnect** | For every output of the array: the element it comes from, and the destinations - a pin, a peripheral trigger input. |
| **Input conditioning** | The synchronization to a clock, the glitch filter, the edge detection and the pulse extension per input. |
| **Software inputs** | Bits written by the software to feed the logic (`Play_Set_SoftwareInput`) and the flags set by the logic that can interrupt the software. |
| **Lock** | The configuration is frozen until the reset. |

Rules:

1. `Play_Set_Config( config )` is applied in a safe order: the array is disabled, the elements and the interconnects are written and read back, then the array is enabled; a configuration
   that references an element or a signal the device does not have is rejected before the first register is written.
2. The software inputs and the flags work while the array runs: `Play_Set_SoftwareInput( index, level )` is atomic, `Play_Get_Flag` and the `FlagCallback` report the events.
3. A reconfiguration of a running array is possible element by element only where the hardware allows it (`Play_Set_Element`); otherwise `Play_Set_Config` stops the
   array, rewrites it and starts it again, which produces a short interruption of the outputs.
4. `Play_Set_Lock` freezes the configuration until the next reset; every later write returns an error.
5. The pins used by the array are put into the right mode (the alternate function of the PLAY) by the module, with the lists of the pins of the device.
6. All parameters are checked before a register is written.

---

## Supported families

Every family gets its own story, its own tasks and its own branches `Dev/<Family>` and `Releases/<Family>` cut from this
master.

| Family | Branch | Array | Status |
|---|---|---|---|
| STM32H5 | `Dev/STM32H5` | `PLAY` on the STM32H5E / H5F lines: 16 logic elements (4-input look-up table and a register), input and output interconnects, synchronization and glitch filters with the edge detection and the pulse extension, software inputs, flags with the interrupt, the software lock | implemented |
| STM32U3, STM32U5, STM32H7, STM32G4, STM32L4, STM32F4, STM32F7 | `Dev/STM32U3` ... | no programmable logic array on the device - the module is a stub that returns `PLAY_REQUEST_ERROR` | planned |

A function without a meaning in a family stays in the interface, returns `PLAY_REQUEST_ERROR` and suppresses the unused
parameters (for example a source signal the device does not have).

---

## Public interface in short (proposal)

| Group | Functions |
|---|---|
| Module management | `Play_Get_ModuleVersion`, `Play_Init`, `Play_Deinit`, `Play_Task`, `Play_Get_DefaultConfig` |
| Configuration | `Play_Set_Config`, `Play_Set_Element`, `Play_Get_Element`, `Play_Set_InputConditioning`, `Play_Set_Lock`, `Play_Get_LockState` |
| Control | `Play_Set_Active`, `Play_Set_Inactive`, `Play_Get_State` |
| Software interface | `Play_Set_SoftwareInput`, `Play_Get_Output`, `Play_Get_Flag`, `Play_Set_FlagClear` |
| Interrupts | `Play_Set_IrqPriority` / `Get`, the callbacks are a part of the configuration |
| Pins | `Play_InitInputGpio`, `Play_InitOutputGpio` |

```c
play_ModuleVersion_t Play_Get_ModuleVersion  ( void );

play_RequestState_t  Play_Init               ( const play_Config_t * const playConfig );
play_RequestState_t  Play_Deinit             ( void );
void                 Play_Task               ( void );
play_RequestState_t  Play_Get_DefaultConfig  ( play_Config_t * const playConfig );

play_RequestState_t  Play_Set_Config         ( const play_Config_t * const playConfig );
play_RequestState_t  Play_Set_Element        ( play_ElementId_t elementId, const play_Element_t * const element );
play_RequestState_t  Play_Set_Active         ( void );
play_RequestState_t  Play_Set_Inactive       ( void );

play_RequestState_t  Play_Set_SoftwareInput  ( play_SoftwareInput_t inputId, play_Level_t level );
play_RequestState_t  Play_Get_Output         ( play_OutputId_t outputId, play_Level_t * const level );
play_RequestState_t  Play_Get_Flag           ( play_FlagId_t flagId, play_FlagState_t * const flagState );
play_RequestState_t  Play_Set_Lock           ( void );
```

Every function returns `PLAY_REQUEST_OK` / `PLAY_REQUEST_ERROR` and checks its parameters and the state of the module
before it touches a register.

| Type | Meaning |
|---|---|
| `play_Config_t` | The element table, the input and the output interconnect tables, the input conditioning, the flags to enable, callbacks, interrupt priority |
| `play_Element_t` | The truth table, the inputs (sources), the output option (combinational / registered) and the register clock |
| `play_Source_t` | The sources of the device: pins, peripheral signals, element outputs, constants, software inputs |
| Callbacks | `FlagCallback( flagId )` |

---

## Usage

### "Start the conversion when the timer is high and the enable pin is low", latched until the software releases

```c
#include "Play_Port.h"

play_Config_t playConfig;

(void)Play_Get_DefaultConfig( &playConfig );

/* element 0: out = timerOutput AND NOT enablePin */
playConfig.Element[ PLAY_ELEMENT_0 ].Input[ 0u ] = PLAY_SRC_TIM1_OC1;
playConfig.Element[ PLAY_ELEMENT_0 ].Input[ 1u ] = PLAY_SRC_PIN_IN0;
playConfig.Element[ PLAY_ELEMENT_0 ].Lut         = PLAY_LUT_A_AND_NOT_B;

/* element 1: an SR latch set by the element 0, cleared by the software input 0 */
playConfig.Element[ PLAY_ELEMENT_1 ].Input[ 0u ] = PLAY_SRC_ELEMENT_0;
playConfig.Element[ PLAY_ELEMENT_1 ].Input[ 1u ] = PLAY_SRC_SOFTWARE_0;
playConfig.Element[ PLAY_ELEMENT_1 ].Input[ 2u ] = PLAY_SRC_ELEMENT_1;               /* its own output: the feedback */
playConfig.Element[ PLAY_ELEMENT_1 ].Lut         = PLAY_LUT_SET_RESET_LATCH;

playConfig.Output[ PLAY_OUTPUT_0 ].Source        = PLAY_ELEMENT_1;
playConfig.Output[ PLAY_OUTPUT_0 ].Destination   = PLAY_DST_ADC_TRIGGER;

(void)Play_Set_Config( &playConfig );
(void)Play_Set_Active();

(void)Play_Set_SoftwareInput( PLAY_SOFTWARE_INPUT_0, PLAY_LEVEL_HIGH );              /* release the latch */
```

---

## Behaviour and limits

- **Glitches.** The elements are glitch-free in the steady state; a reconfiguration of a running array can glitch the outputs - the module therefore stops the array to reload it.
- **Timing.** The delay through an element is a few nanoseconds; the registered paths are clocked by the selected clock; the maximum frequency is in the datasheet.
- **Low power.** The array works in the low-power modes where the clocks and the sources it uses run; a wake-up by a flag is possible on the families that route it.
- **Documentation of the logic.** The truth table helpers document the bit order of the table; a complex logic should keep its schematic or the equations next to the
  configuration (the comments in the code).
- **Not part of the first version:** the graphical or the text description (HDL) of the logic and the generation of the tables from it, the dynamic partial reconfiguration during the
  operation, the combination of several arrays.

---

## STM32H5 implementation

Hardware facts of the `PLAY1` peripheral (RM0517, chapter 24) and the way the interface maps to them. The implementation differs from the
proposal above where the hardware does:

- **Clock.** The kernel clock (the play clock) is a member of `play_Config_t` (`ClkSource`: PCLK3, PLL2P, PLL3R, LSE, LSI, CLKP), it is
  used by `Play_Init`. The clock enable, the register clock and the reset go through the Rcc module (`RCC_PERIPH_PLAY1_*`).
- **Run and configuration.** The configuration registers are writable only while `PLAY_CFGCR.UNLOCK = 1` and the registers of the elements
  are held in reset then. `Play_Set_Inactive` sets the bit, `Play_Set_Active` clears it. `Play_Set_Config` does the safe order (stop,
  write the filters, the elements, the outputs and the flags with the read-back of every register, start). Because the hardware
  write protects the configuration while the array runs, `Play_Set_Element` and `Play_Set_InputConditioning` work **only while the
  array is stopped**; to change a running array use `Play_Set_Config`.
- **Lock.** The hardware bit can be set again by software, so `Play_Set_Lock` is a lock of the module: after it every function that
  changes the configuration, stops the array or deinitializes the module returns an error until the reset. The array must run.
- **Element.** `play_Element_t` has the truth table, four input sources and the clock enable of the register. There is no "output
  option" of the element: the hardware gives both the direct output and the registered output of every element, the consumer
  chooses (`PLAY_SRC_DIRECT_n` / `PLAY_SRC_REGISTERED_n`, `PLAY_OUT_SRC_*`). The register is clocked at every cycle where the
  `ClockEnable` signal is high (`PLAY_CE_ALWAYS`, `PLAY_CE_SOFTWARE_WRITE`, an array input, a software input or the registered
  output of another element).
- **Cascade.** The direct output of an element can be used only by the elements that follow it (RM Table 199, left to right in a group of
  four, a group sees the groups before it); the other references are rejected before the first register is written. `PLAY_SRC_ZERO` is
  the constant 0 (the module picks a selection code that reads 0 on the element). An unused input of a truth table must not change
  the output.
- **Inputs.** Array input n selects its signal with the pre-multiplexer (`PLAY_PREMUX_PIN` = the pin PLAY_INn on every input,
  `PLAY_PREMUX_INn_<signal>` = an internal signal of the input n from RM0517 Table 195 / RM0481 Table 183, e.g.
  `PLAY_PREMUX_IN3_NMI`; a signal of another input is rejected), then the filter (`FilterWidth` cycles, 0 = bypass) and the edge detection.
  Without the filter and the edge detection the input is not synchronized and may drive only combinatorial logic.
- **Outputs.** The outputs have fixed destinations (pins `PLAY_OUTn` and the internal signals of the RM Table 196: timer ETR / break /
  trigger inputs, LPTIM, ADC and DAC triggers, DTS, EXTI line 64 and GPDMA trigger 72), so there is no destination field; the
  source of the output is `play_OutputSource_t`. `Play_Get_Output` reads the raw level of the connected element output from `PLAY_OSR`
  (it can change asynchronously). The signals of the Tim, Comp and Adc modules are only configured by those modules, there is no
  link in this module.
- **Flags.** One flag for every direct and every registered output (32 flags), the edge that sets it and the interrupt enable are in
  `play_Config_t`. The interrupt handler clears every enabled flag that is set and calls `FlagCallback( flagId )`.
  `Play_Task` has nothing to do (flags are served by the interrupt). A flag is set about one play clock plus three bus clock periods
  after the transition.
- **Software inputs.** Written atomically through `PLAY_SWINSET` / `PLAY_SWINCLR`. A write is passed to the play clock domain and a second
  write to the same register is ignored until it completes; the function waits (bounded) for the busy flag and returns an error on
  the timeout (play clock stopped).
- **Pins.** `play_InputPin_t` and `play_OutputPin_t` are generated from the STM32CubeMX database (alternate function 14).
- **Truth table helpers.** `PLAY_LUT_AND2`, `PLAY_LUT_OR2`, `PLAY_LUT_XOR2`, `PLAY_LUT_A_AND_NOT_B`, `PLAY_LUT_MUX` and
  `PLAY_LUT_SET_RESET_LATCH`; bit n of a table is the output for the input combination n (input 0 = bit 0).
- **Low power.** The play clock may run in Stop mode where its source runs; the registers are not accessible then. In Standby the PLAY
  must be configured again.
- **Not verified on hardware.** The integration tests were compiled and linked only, no board has the PLAY.

---

## Dependencies

- **Rcc** - peripheral clock, the register clock sources, reset
- **Nvic** - interrupt
- **Gpio** - the input and the output pins
- **Tim**, **Comp**, **Adc** - the producers and the consumers of the signals (configured by their modules)
- **RAL (Register Abstraction Layer)** - used internally to access the registers

All mandatory RCC, NVIC and GPIO configurations are handled internally.

---

## Testing

- **Unit tests** (host, Unity + CMock + RegMem): the table helper constants evaluated on the host for every input combination, the configuration application order (disabled,
  loaded, enabled), the rejected references to missing elements / sources, the software inputs, the flags and the callbacks, the lock.
- **Integration tests** (target, probe-rs): the truth tables measured on the pins with a stimulus from the timers and the GPIO, the latch with the software release, the
  signal routed to a peripheral trigger, the operation in the Stop mode.

---

## Interface conventions

The module follows the common rules of the MCAL layer, so that it behaves like the other modules:

- **Lists instead of free members.** Everything that the hardware restricts (the pins, the kernel clock sources, the DMA
  channels, the triggers and the other selectable sources) is a `typedef enum` list with exactly the items that are valid
  for the device line; a pin is an item `PLAY_<SIGNAL>_PIN_<INSTANCE>_P<port><pin>` and there is an `*_UNUSED` item. A choice
  that is not in the list cannot be written.
- **Own peripheral only.** The module calls only the registers / LL functions of its own peripheral. The clocks, the
  interrupts, the pins, the DMA and the EXTI lines go through the API of the Rcc, Nvic, Gpio, Gpdma and Exti modules; a
  missing function is added to that module, it is not bypassed.
- **Init verifies itself.** `Play_Init` checks the result at the end; when it is not as required, the module is
  deinitialized and an error is returned. The waiting for the hardware is a loop on the register state with a timeout,
  never a blind delay.
- **Transfer modes.** Where the module moves data, the POLL (served by `Play_Task`), ISR and DMA modes have the same
  configuration structure, the same request and the same callbacks (error, half transfer, transfer complete).
- **Flags and states are enums of the module** (`play_FunctionState_t`, `play_FlagState_t`), the limits and the constants are
  named, there are no magic numbers in the interface.
- **Unsupported functions stay.** A function without a meaning in a family keeps its signature, suppresses the unused
  parameters and returns `PLAY_REQUEST_ERROR`.
- **Documentation.** Every function and type has a Doxygen description, the main header has the `\defgroup`.

---

## Repository layout and branches

The master holds this README and the license. The family branches (`Dev/<Family>`, `Releases/<Family>`) hold:

| Path | Content |
|---|---|
| `README.md` | README of the family: the instances of the device, specifics, errata, status |
| `Play_Port.h`, `Play_Types.h` | Public interface (identical in all families) |
| `Play*.c`, `Play.h` | Implementation of the family |
| `CMakeLists.txt` | Library `Play_Lib` of the EmBi platform |
| `Tests/UnitTests` | Unit tests (Unity + CMock + RegMem) |
| `Tests/IntegrationTests` | Integration tests on the target (probe-rs) |

A change of the public interface is made in all families.

---

## CMake integration

```cmake
target_link_libraries( User_Lib PRIVATE Play_Lib )
```

1. Link `Play_Lib` to your CMake library.
2. Include `Play_Port.h` in your project.
3. Configure the module as needed for your hardware.

---

## License

This project is licensed under the **Creative Commons Attribution-NonCommercial 4.0 International (CC BY-NC 4.0)**.

You are free to use, modify, and share this work for **non-commercial purposes**, provided appropriate credit is given.

See [LICENSE.md](LICENSE.md) for full terms or visit [creativecommons.org/licenses/by-nc/4.0](https://creativecommons.org/licenses/by-nc/4.0/).

---

## Authors

- **Mr.Nobody** - [embedbits.com](https://embedbits.com)

Contributions are welcome! Please open a pull request.
