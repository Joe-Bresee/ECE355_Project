//
// This file is part of the GNU ARM Eclipse distribution.
// Copyright (c) 2014 Liviu Ionescu.
//

// ----------------------------------------------------------------------------

#include <stdio.h>
#include "diag/Trace.h"
#include <string.h>

#include "cmsis/cmsis_device.h"

// ----------------------------------------------------------------------------
//
// STM32F0 led blink sample (trace via $(trace)).
//
// In debug configurations, demonstrate how to print a greeting message
// on the trace device. In release configurations the message is
// simply discarded.
//
// To demonstrate POSIX retargetting, reroute the STDOUT and STDERR to the
// trace device and display messages on both of them.
//
// Then demonstrates how to blink a led with 1Hz, using a
// continuous loop and SysTick delays.
//
// On DEBUG, the uptime in seconds is also displayed on the trace device.
//
// Trace support is enabled by adding the TRACE macro definition.
// By default the trace messages are forwarded to the $(trace) output,
// but can be rerouted to any device or completely suppressed, by
// changing the definitions required in system/src/diag/trace_impl.c
// (currently OS_USE_TRACE_ITM, OS_USE_TRACE_SEMIHOSTING_DEBUG/_STDOUT).
//
// The external clock frequency is specified as a preprocessor definition
// passed to the compiler via a command line option (see the 'C/C++ General' ->
// 'Paths and Symbols' -> the 'Symbols' tab, if you want to change it).
// The value selected during project creation was HSE_VALUE=48000000.
//
/// Note: The default clock settings take the user defined HSE_VALUE and try
// to reach the maximum possible system clock. For the default 8MHz input
// the result is guaranteed, but for other values it might not be possible,
// so please adjust the PLL settings in system/src/cmsis/system_stm32f0xx.c
//


// ----- main() ---------------------------------------------------------------

// Sample pragmas to cope with warnings. Please note the related line at
// the end of this function, used to pop the compiler diagnostics status.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wmissing-declarations"
#pragma GCC diagnostic ignored "-Wreturn-type"



/*** This is partial code for accessing LED Display via SPI interface. ***/

uint16_t Freq = 0;  // Example: measured frequency value (global variable)
uint16_t Res = 0;   // Example: measured resistance value (global variable)

int debug = 0;

void oled_Write(unsigned char);
void oled_Write_Cmd(unsigned char);
void oled_Write_Data(unsigned char);

void oled_config(void);

void refresh_OLED(void);


SPI_HandleTypeDef SPI_Handle;

//
// LED Display initialization commands
//
unsigned char oled_init_cmds[] =
{
    0xAE,
    0x20, 0x00,
    0x40,
    0xA0 | 0x01,
    0xA8, 0x40 - 1,
    0xC0 | 0x08,
    0xD3, 0x00,
    0xDA, 0x32,
    0xD5, 0x80,
    0xD9, 0x22,
    0xDB, 0x30,
    0x81, 0xFF,
    0xA4,
    0xA6,
    0xAD, 0x30,
    0x8D, 0x10,
    0xAE | 0x01,
    0xC0,
    0xA0
};


//
// Character specifications for LED Display (1 row = 8 bytes = 1 ASCII character)
// Example: to display '4', retrieve 8 data bytes stored in Characters[52][X] row
//          (where X = 0, 1, ..., 7) and send them one by one to LED Display.
// Row number = character ASCII code (e.g., ASCII code of '4' is 0x34 = 52)
//
unsigned char Characters[][8] = {
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // SPACE
    {0b00000000, 0b00000000, 0b01011111, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // !
    {0b00000000, 0b00000111, 0b00000000, 0b00000111, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // "
    {0b00010100, 0b01111111, 0b00010100, 0b01111111, 0b00010100,0b00000000, 0b00000000, 0b00000000},  // #
    {0b00100100, 0b00101010, 0b01111111, 0b00101010, 0b00010010,0b00000000, 0b00000000, 0b00000000},  // $
    {0b00100011, 0b00010011, 0b00001000, 0b01100100, 0b01100010,0b00000000, 0b00000000, 0b00000000},  // %
    {0b00110110, 0b01001001, 0b01010101, 0b00100010, 0b01010000,0b00000000, 0b00000000, 0b00000000},  // &
    {0b00000000, 0b00000101, 0b00000011, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // '
    {0b00000000, 0b00011100, 0b00100010, 0b01000001, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // (
    {0b00000000, 0b01000001, 0b00100010, 0b00011100, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // )
    {0b00010100, 0b00001000, 0b00111110, 0b00001000, 0b00010100,0b00000000, 0b00000000, 0b00000000},  // *
    {0b00001000, 0b00001000, 0b00111110, 0b00001000, 0b00001000,0b00000000, 0b00000000, 0b00000000},  // +
    {0b00000000, 0b01010000, 0b00110000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // ,
    {0b00001000, 0b00001000, 0b00001000, 0b00001000, 0b00001000,0b00000000, 0b00000000, 0b00000000},  // -
    {0b00000000, 0b01100000, 0b01100000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // .
    {0b00100000, 0b00010000, 0b00001000, 0b00000100, 0b00000010,0b00000000, 0b00000000, 0b00000000},  // /
    {0b00111110, 0b01010001, 0b01001001, 0b01000101, 0b00111110,0b00000000, 0b00000000, 0b00000000},  // 0
    {0b00000000, 0b01000010, 0b01111111, 0b01000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // 1
    {0b01000010, 0b01100001, 0b01010001, 0b01001001, 0b01000110,0b00000000, 0b00000000, 0b00000000},  // 2
    {0b00100001, 0b01000001, 0b01000101, 0b01001011, 0b00110001,0b00000000, 0b00000000, 0b00000000},  // 3
    {0b00011000, 0b00010100, 0b00010010, 0b01111111, 0b00010000,0b00000000, 0b00000000, 0b00000000},  // 4
    {0b00100111, 0b01000101, 0b01000101, 0b01000101, 0b00111001,0b00000000, 0b00000000, 0b00000000},  // 5
    {0b00111100, 0b01001010, 0b01001001, 0b01001001, 0b00110000,0b00000000, 0b00000000, 0b00000000},  // 6
    {0b00000011, 0b00000001, 0b01110001, 0b00001001, 0b00000111,0b00000000, 0b00000000, 0b00000000},  // 7
    {0b00110110, 0b01001001, 0b01001001, 0b01001001, 0b00110110,0b00000000, 0b00000000, 0b00000000},  // 8
    {0b00000110, 0b01001001, 0b01001001, 0b00101001, 0b00011110,0b00000000, 0b00000000, 0b00000000},  // 9
    {0b00000000, 0b00110110, 0b00110110, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // :
    {0b00000000, 0b01010110, 0b00110110, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // ;
    {0b00001000, 0b00010100, 0b00100010, 0b01000001, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // <
    {0b00010100, 0b00010100, 0b00010100, 0b00010100, 0b00010100,0b00000000, 0b00000000, 0b00000000},  // =
    {0b00000000, 0b01000001, 0b00100010, 0b00010100, 0b00001000,0b00000000, 0b00000000, 0b00000000},  // >
    {0b00000010, 0b00000001, 0b01010001, 0b00001001, 0b00000110,0b00000000, 0b00000000, 0b00000000},  // ?
    {0b00110010, 0b01001001, 0b01111001, 0b01000001, 0b00111110,0b00000000, 0b00000000, 0b00000000},  // @
    {0b01111110, 0b00010001, 0b00010001, 0b00010001, 0b01111110,0b00000000, 0b00000000, 0b00000000},  // A
    {0b01111111, 0b01001001, 0b01001001, 0b01001001, 0b00110110,0b00000000, 0b00000000, 0b00000000},  // B
    {0b00111110, 0b01000001, 0b01000001, 0b01000001, 0b00100010,0b00000000, 0b00000000, 0b00000000},  // C
    {0b01111111, 0b01000001, 0b01000001, 0b00100010, 0b00011100,0b00000000, 0b00000000, 0b00000000},  // D
    {0b01111111, 0b01001001, 0b01001001, 0b01001001, 0b01000001,0b00000000, 0b00000000, 0b00000000},  // E
    {0b01111111, 0b00001001, 0b00001001, 0b00001001, 0b00000001,0b00000000, 0b00000000, 0b00000000},  // F
    {0b00111110, 0b01000001, 0b01001001, 0b01001001, 0b01111010,0b00000000, 0b00000000, 0b00000000},  // G
    {0b01111111, 0b00001000, 0b00001000, 0b00001000, 0b01111111,0b00000000, 0b00000000, 0b00000000},  // H
    {0b01000000, 0b01000001, 0b01111111, 0b01000001, 0b01000000,0b00000000, 0b00000000, 0b00000000},  // I
    {0b00100000, 0b01000000, 0b01000001, 0b00111111, 0b00000001,0b00000000, 0b00000000, 0b00000000},  // J
    {0b01111111, 0b00001000, 0b00010100, 0b00100010, 0b01000001,0b00000000, 0b00000000, 0b00000000},  // K
    {0b01111111, 0b01000000, 0b01000000, 0b01000000, 0b01000000,0b00000000, 0b00000000, 0b00000000},  // L
    {0b01111111, 0b00000010, 0b00001100, 0b00000010, 0b01111111,0b00000000, 0b00000000, 0b00000000},  // M
    {0b01111111, 0b00000100, 0b00001000, 0b00010000, 0b01111111,0b00000000, 0b00000000, 0b00000000},  // N
    {0b00111110, 0b01000001, 0b01000001, 0b01000001, 0b00111110,0b00000000, 0b00000000, 0b00000000},  // O
    {0b01111111, 0b00001001, 0b00001001, 0b00001001, 0b00000110,0b00000000, 0b00000000, 0b00000000},  // P
    {0b00111110, 0b01000001, 0b01010001, 0b00100001, 0b01011110,0b00000000, 0b00000000, 0b00000000},  // Q
    {0b01111111, 0b00001001, 0b00011001, 0b00101001, 0b01000110,0b00000000, 0b00000000, 0b00000000},  // R
    {0b01000110, 0b01001001, 0b01001001, 0b01001001, 0b00110001,0b00000000, 0b00000000, 0b00000000},  // S
    {0b00000001, 0b00000001, 0b01111111, 0b00000001, 0b00000001,0b00000000, 0b00000000, 0b00000000},  // T
    {0b00111111, 0b01000000, 0b01000000, 0b01000000, 0b00111111,0b00000000, 0b00000000, 0b00000000},  // U
    {0b00011111, 0b00100000, 0b01000000, 0b00100000, 0b00011111,0b00000000, 0b00000000, 0b00000000},  // V
    {0b00111111, 0b01000000, 0b00111000, 0b01000000, 0b00111111,0b00000000, 0b00000000, 0b00000000},  // W
    {0b01100011, 0b00010100, 0b00001000, 0b00010100, 0b01100011,0b00000000, 0b00000000, 0b00000000},  // X
    {0b00000111, 0b00001000, 0b01110000, 0b00001000, 0b00000111,0b00000000, 0b00000000, 0b00000000},  // Y
    {0b01100001, 0b01010001, 0b01001001, 0b01000101, 0b01000011,0b00000000, 0b00000000, 0b00000000},  // Z
    {0b01111111, 0b01000001, 0b00000000, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // [
    {0b00010101, 0b00010110, 0b01111100, 0b00010110, 0b00010101,0b00000000, 0b00000000, 0b00000000},  // back slash
    {0b00000000, 0b00000000, 0b00000000, 0b01000001, 0b01111111,0b00000000, 0b00000000, 0b00000000},  // ]
    {0b00000100, 0b00000010, 0b00000001, 0b00000010, 0b00000100,0b00000000, 0b00000000, 0b00000000},  // ^
    {0b01000000, 0b01000000, 0b01000000, 0b01000000, 0b01000000,0b00000000, 0b00000000, 0b00000000},  // _
    {0b00000000, 0b00000001, 0b00000010, 0b00000100, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // `
    {0b00100000, 0b01010100, 0b01010100, 0b01010100, 0b01111000,0b00000000, 0b00000000, 0b00000000},  // a
    {0b01111111, 0b01001000, 0b01000100, 0b01000100, 0b00111000,0b00000000, 0b00000000, 0b00000000},  // b
    {0b00111000, 0b01000100, 0b01000100, 0b01000100, 0b00100000,0b00000000, 0b00000000, 0b00000000},  // c
    {0b00111000, 0b01000100, 0b01000100, 0b01001000, 0b01111111,0b00000000, 0b00000000, 0b00000000},  // d
    {0b00111000, 0b01010100, 0b01010100, 0b01010100, 0b00011000,0b00000000, 0b00000000, 0b00000000},  // e
    {0b00001000, 0b01111110, 0b00001001, 0b00000001, 0b00000010,0b00000000, 0b00000000, 0b00000000},  // f
    {0b00001100, 0b01010010, 0b01010010, 0b01010010, 0b00111110,0b00000000, 0b00000000, 0b00000000},  // g
    {0b01111111, 0b00001000, 0b00000100, 0b00000100, 0b01111000,0b00000000, 0b00000000, 0b00000000},  // h
    {0b00000000, 0b01000100, 0b01111101, 0b01000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // i
    {0b00100000, 0b01000000, 0b01000100, 0b00111101, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // j
    {0b01111111, 0b00010000, 0b00101000, 0b01000100, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // k
    {0b00000000, 0b01000001, 0b01111111, 0b01000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // l
    {0b01111100, 0b00000100, 0b00011000, 0b00000100, 0b01111000,0b00000000, 0b00000000, 0b00000000},  // m
    {0b01111100, 0b00001000, 0b00000100, 0b00000100, 0b01111000,0b00000000, 0b00000000, 0b00000000},  // n
    {0b00111000, 0b01000100, 0b01000100, 0b01000100, 0b00111000,0b00000000, 0b00000000, 0b00000000},  // o
    {0b01111100, 0b00010100, 0b00010100, 0b00010100, 0b00001000,0b00000000, 0b00000000, 0b00000000},  // p
    {0b00001000, 0b00010100, 0b00010100, 0b00011000, 0b01111100,0b00000000, 0b00000000, 0b00000000},  // q
    {0b01111100, 0b00001000, 0b00000100, 0b00000100, 0b00001000,0b00000000, 0b00000000, 0b00000000},  // r
    {0b01001000, 0b01010100, 0b01010100, 0b01010100, 0b00100000,0b00000000, 0b00000000, 0b00000000},  // s
    {0b00000100, 0b00111111, 0b01000100, 0b01000000, 0b00100000,0b00000000, 0b00000000, 0b00000000},  // t
    {0b00111100, 0b01000000, 0b01000000, 0b00100000, 0b01111100,0b00000000, 0b00000000, 0b00000000},  // u
    {0b00011100, 0b00100000, 0b01000000, 0b00100000, 0b00011100,0b00000000, 0b00000000, 0b00000000},  // v
    {0b00111100, 0b01000000, 0b00111000, 0b01000000, 0b00111100,0b00000000, 0b00000000, 0b00000000},  // w
    {0b01000100, 0b00101000, 0b00010000, 0b00101000, 0b01000100,0b00000000, 0b00000000, 0b00000000},  // x
    {0b00001100, 0b01010000, 0b01010000, 0b01010000, 0b00111100,0b00000000, 0b00000000, 0b00000000},  // y
    {0b01000100, 0b01100100, 0b01010100, 0b01001100, 0b01000100,0b00000000, 0b00000000, 0b00000000},  // z
    {0b00000000, 0b00001000, 0b00110110, 0b01000001, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // {
    {0b00000000, 0b00000000, 0b01111111, 0b00000000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // |
    {0b00000000, 0b01000001, 0b00110110, 0b00001000, 0b00000000,0b00000000, 0b00000000, 0b00000000},  // }
    {0b00001000, 0b00001000, 0b00101010, 0b00011100, 0b00001000,0b00000000, 0b00000000, 0b00000000},  // ~
    {0b00001000, 0b00011100, 0b00101010, 0b00001000, 0b00001000,0b00000000, 0b00000000, 0b00000000}   // <-
};



void SystemClock48MHz( void )
{
//
// Disable the PLL
//
    RCC->CR &= ~(RCC_CR_PLLON);
//
// Wait for the PLL to unlock
//
    while (( RCC->CR & RCC_CR_PLLRDY ) != 0 );
//
// Configure the PLL for a 48MHz system clock
//
    RCC->CFGR = 0x00280000;

//
// Enable the PLL
//
    RCC->CR |= RCC_CR_PLLON;

//
// Wait for the PLL to lock
//
    while (( RCC->CR & RCC_CR_PLLRDY ) != RCC_CR_PLLRDY );

//
// Switch the processor to the PLL clock source
//
    RCC->CFGR = ( RCC->CFGR & (~RCC_CFGR_SW_Msk)) | RCC_CFGR_SW_PLL;

//
// Update the system with the new clock frequency
//
    SystemCoreClockUpdate();

}


/* Clock prescaler for TIM2 timer: no prescaling */
#define myTIM2_PRESCALER ((uint16_t)0x0000)
/* Maximum possible setting for overflow */
#define myTIM2_PERIOD ((uint32_t)0xFFFFFFFF)

void myGPIOA_Init(void);
void myGPIOB_Init(void);
void myTIM2_Init(void);
void myTIM3_Init(void);
void myEXTI_Init(void);
void myADC_Init(void);
void myDAC_Init(void);

uint16_t myADC_read_pot(void);
uint16_t calculate_Res(uint16_t);
void calculate_voltage(uint16_t);
void myDAC_Write(uint16_t);

volatile int timerTriggered = 0;
volatile int active_source = 0; //0 means function generator (PB2) , 1 means 555 timer (PB3)

int main(int argc, char* argv[])
{

	HAL_Init();
	SystemClock48MHz();
	HAL_InitTick(TICK_INT_PRIORITY);

	trace_printf("System clock: %u Hz\n", SystemCoreClock);

	RCC->APB2ENR |= RCC_APB2ENR_SYSCFGCOMPEN;  /* Enable SYSCFG clock */

	myGPIOA_Init();
	myGPIOB_Init();		/* Initialize I/O port PB */
	myTIM2_Init();		/* Initialize timer TIM2 */
	myTIM3_Init();		/* Initialize timer TIM3 */
	oled_config();

	myADC_Init();
	myDAC_Init();
	myEXTI_Init();		/* Initialize EXTI */

	while (1)
	{
		refresh_OLED();
		uint16_t raw_val = myADC_read_pot();

		if(debug) {
			trace_printf("raw val: %u\n", raw_val);
		}
		Res = calculate_Res(raw_val);
		calculate_voltage(raw_val);

		if (debug){
			trace_printf("Res: %u\n", Res);
		}

		myDAC_Write(raw_val); // Outputs proportional voltage (0V to 3.3V) on PA4
	}

	return 0;
}

void myGPIOA_Init(void){
	/* Enable clock for GPIOA peripheral */
	// Relevant register: RCC->AHBENR
	RCC->AHBENR |= RCC_AHBENR_GPIOAEN;
	/* Configure PA0 as input */
	// Relevant register: GPIOA->MODER
	GPIOA->MODER &= ~(3U << (0*2)); //sets PA0 to input, doesnt affect other pins

	/* Ensure no pull-up/pull-down for PA0 */
	// Relevant register: GPIOA->PUPDR
	GPIOA->PUPDR &= ~(3U << (0*2));;
}

void myGPIOB_Init()
{
	/* Enable clock for GPIOB peripheral */
	// Relevant register: RCC->AHBENR
	RCC->AHBENR |= 0x40000;
	/* Configure PB2 as input */
	// Relevant register: GPIOB->MODER
	GPIOB->MODER = 0x00; //sets all input bits to 0, should be ok to get PB2 enabled

	/* Ensure no pull-up/pull-down for PB2 */
	// Relevant register: GPIOB->PUPDR
	GPIOB->PUPDR = 0x00;

	//--------------------------PB3--------------------------
	/* Configure as input */
	// Relevant register: GPIOB->MODER
	GPIOB->MODER &= ~(3U << (3*2)); //set PB3 to input, keep other bits the same

	/* Ensure no pull-up/pull-down for PB3 */
	// Relevant register: GPIOB->PUPDR
	GPIOB->PUPDR &= ~(3U << (3*2));

	//--------------------------PB13 & PB15--------------------------
	/* Configure as AF0 */
	// Relevant register: GPIOB->MODER
	GPIOB->MODER &= ~(3U << (13*2)); //clear PB13 bits first
	GPIOB->MODER |= (2U << (13*2)); //set Pb13 to AF0

	/* Configure as AF0 */
	// Relevant register: GPIOB->MODER
	GPIOB->MODER &= ~(3U << (15*2)); //clear PB13 bits first
	GPIOB->MODER |= (2U << (15*2)); //set Pb13 to AF0

	//--------------------------PB8, PB9, PB11--------------------------
	GPIOB->MODER &= ~(3U << (8*2)); //clear bits first
	GPIOB->MODER |= (1U << (8*2)); //set Pb8 to output

	GPIOB->MODER &= ~(3U << (9*2)); //clear bits first
	GPIOB->MODER |= (1U << (9*2)); //set Pb9 to output

	GPIOB->MODER &= ~(3U << (11*2)); //clear bits first
	GPIOB->MODER |= (1U << (11*2)); //set pb11 to output
}

void myTIM2_Init()
{
	/* Enable clock for TIM2 peripheral */
	// Relevant register: RCC->APB1ENR
	RCC->APB1ENR |= 0x01;

	/* Configure TIM2: buffer auto-reload, count up, stop on overflow,
	 * enable update events, interrupt on overflow only */
	// Relevant register: TIM2->CR1
	TIM2->CR1 |= 0x008C;

	/* Set clock prescaler value */
	TIM2->PSC = myTIM2_PRESCALER;
	/* Set auto-reloaded delay */
	TIM2->ARR = myTIM2_PERIOD;

	/* Update timer registers */
	// Relevant register: TIM2->EGR
	TIM2->EGR |= 0x0001;

	/* Assign TIM2 interrupt priority = 0 in NVIC */
	// Relevant register: NVIC->IP[3], or use NVIC_SetPriority
	NVIC_SetPriority(TIM2_IRQn, 0);

	/* Enable TIM2 interrupts in NVIC */
	// Relevant register: NVIC->ISER[0], or use NVIC_EnableIRQ
	NVIC_EnableIRQ(TIM2_IRQn);

	/* Enable update interrupt generation */
	// Relevant register: TIM2->DIER
	TIM2->DIER |= 0x0001;
}

void myTIM3_Init()
{
	/* Enable clock for TIM3 peripheral */
	// Relevant register: RCC->APB1ENR
	RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

	/* Configure TIM3: buffer auto-reload, count up, stop on overflow,
	 * enable update events, interrupt on overflow only */
	// Relevant register: TIM3->CR1
	TIM3->CR1 |= TIM_CR1_OPM;

	/* Set clock prescaler value */
	TIM3->PSC = 4800 - 1; //48mhz
	/* Set auto-reloaded delay */
	TIM3->ARR = 1000 - 1;  //100ms (1000ticks)

	/* Update timer registers */
	// Relevant register: TIM2->EGR
	TIM3->EGR |= TIM_EGR_UG;

	TIM3->SR &= ~TIM_SR_UIF;
}

void myEXTI_Init()
{
	/* Map EXTI2 line to PB2 */
	// Relevant register: SYSCFG->EXTICR[0]
	SYSCFG->EXTICR[0] |= 0x0100;

	/* EXTI2 line interrupts: set rising-edge trigger */
	// Relevant register: EXTI->RTSR
	EXTI->RTSR |= 0x0004;

	/* Unmask interrupts from EXTI2 line */
	// Relevant register: EXTI->IMR
	EXTI->IMR |= 0x0004;

	/* Assign EXTI2 interrupt priority = 0 in NVIC */
	// Relevant register: NVIC->IP[2], or use NVIC_SetPriority
	NVIC_SetPriority(EXTI2_3_IRQn, 0);

	/* Enable EXTI2 interrupts in NVIC */
	// Relevant register: NVIC->ISER[0], or use NVIC_EnableIRQ
	NVIC_EnableIRQ(EXTI2_3_IRQn);

	//--------------------------EXTI3--------------------------
	/* Map EXTI3 line to PB3*/
	// Relevant register: SYSCFG->EXTICR[0]
	SYSCFG->EXTICR[0] &= ~SYSCFG_EXTICR1_EXTI3_Msk; //clear the bits for EXTI3
	SYSCFG->EXTICR[0] |= SYSCFG_EXTICR1_EXTI3_PB; //set EXTI3 to port B

	/* EXTI3 line interrupts: set rising-edge trigger */
	// Relevant register: EXTI->RTSR
	EXTI->RTSR |= EXTI_RTSR_TR3; //button is active high so it acts like a rising edge, we want to set the bit so it needs to b |=

	/* Unmask interrupts from EXTI3 line */
	// Relevant register: EXTI->IMR
	EXTI->IMR |= EXTI_IMR_MR3;

	//--------------------------EXTI0--------------------------
	/* Map EXTI0 line to PA0*/
	// Relevant register: SYSCFG->EXTICR[0]
	SYSCFG->EXTICR[0] &= ~SYSCFG_EXTICR1_EXTI0_Msk; //keep other bits in the register the same, and enable EXTI0

	/* EXTI0 line interrupts: set rising-edge trigger */
	// Relevant register: EXTI->RTSR
	EXTI->RTSR |= EXTI_RTSR_TR0; //button is active high so it acts like a rising edge, we want to set the bit so it needs to b |=

	/* Unmask interrupts from EXTI0 line */
	// Relevant register: EXTI->IMR
	EXTI->IMR |= EXTI_IMR_MR0;

	/* Assign EXTI0 interrupt priority = 0 in NVIC */
	// Relevant register: NVIC->IP[2], or use NVIC_SetPriority
	NVIC_SetPriority(EXTI0_1_IRQn, 0);

	/* Enable EXTI0 interrupts in NVIC */
	// Relevant register: NVIC->ISER[0], or use NVIC_EnableIRQ
	NVIC_EnableIRQ(EXTI0_1_IRQn);
}


/* This handler is declared in system/src/cmsis/vectors_stm32f051x8.c */
void TIM2_IRQHandler()
{
	/* Check if update interrupt flag is indeed set */
	if ((TIM2->SR & TIM_SR_UIF) != 0)
	{
		trace_printf("\n*** Overflow! ***\n");

		/* Clear update interrupt flag */
		// Relevant register: TIM2->SR

		TIM2->SR &= ~(1 << 0);
		/* Restart stopped timer */
		// Relevant register: TIM2->CR1
		TIM2->CR1 |= 0x0001;
	}
}


/* This handler is declared in system/src/cmsis/vectors_stm32f051x8.c */
void EXTI2_3_IRQHandler()
{
	/* Check if EXTI2 interrupt pending flag is indeed set */
		if ((EXTI->PR & EXTI_PR_PR2) != 0)
		{
			/* Only do the timer math if the Function Generator is the active source */
					if (active_source == 0)
					{
						if (timerTriggered == 0)
						{
							/* First edge: Clear CNT and start TIM2 */
							TIM2->CNT = 0;
							TIM2->CR1 |= TIM_CR1_CEN;
							timerTriggered = 1;
						}
						else
						{
							/* Second edge: Stop TIM2, calculate frequency, print */
							TIM2->CR1 &= ~TIM_CR1_CEN;
							unsigned int count = TIM2->CNT;
							Freq = SystemCoreClock / count;

							if(debug){
								trace_printf("Func Gen (PB2) Freq: %u Hz\n", Freq);
							}

							timerTriggered = 0;
						}
					}

					/* ALWAYS clear EXTI2 pending flag, even if ignored */
					EXTI->PR = EXTI_PR_PR2;
		}

		/* Check if EXTI3 interrupt pending flag is indeed set */
			if ((EXTI->PR & EXTI_PR_PR3) != 0)
			{
				/* Only do the timer math if the Function Generator is the active source */
						if (active_source)
						{
							if (timerTriggered == 0)
							{
								/* First edge: Clear CNT and start TIM2 */
								TIM2->CNT = 0;
								TIM2->CR1 |= TIM_CR1_CEN;
								timerTriggered = 1;
							}
							else
							{
								/* Second edge: Stop TIM2, calculate frequency, print */
								TIM2->CR1 &= ~TIM_CR1_CEN;
								unsigned int count = TIM2->CNT;
								Freq = SystemCoreClock / count;

								if(debug){
								trace_printf("555 Timer (PB3) Freq: %u Hz\n", Freq);
								}

								timerTriggered = 0;
							}
						}

						/* ALWAYS clear EXTI3 pending flag, even if ignored */
						EXTI->PR = EXTI_PR_PR3;
			}
}

void EXTI0_1_IRQHandler()
{
	/* Check if EXTI0 interrupt pending flag is indeed set */
		if ((EXTI->PR & EXTI_PR_PR0) != 0)
		{
			/* Source is function generator, we want to switch to 555: */
			active_source ^= 1; //toggle flag

			if (active_source == 0) {
			            trace_printf("Switched to Function Generator (PB2)\n");
			        } else {
			            trace_printf("Switched to 555 Timer (PB3)\n");
			        }

			/* 3. Clear EXTI0 interrupt pending flag (EXTI->PR) */
			/* NOTE: A pending register (PR) bit is cleared by writing 1 to it[cite: 33, 48]. */
			EXTI->PR = EXTI_PR_PR0;
		}
}

void myADC_Init() {

//
//	enable related clocks (other already enabled)
	RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

//	Set PA1 to analog
	GPIOA->MODER |= GPIO_MODER_MODER1;
	GPIOA->PUPDR &= ~GPIO_PUPDR_PUPDR1;



//	wait until ready
	while((ADC1->CR & ADC_CR_ADEN) != 0) {
	        ADC1->CR |= ADC_CR_ADDIS;
	        while ((ADC1->CR & ADC_CR_ADEN) != 0);
	    }

	ADC1->CR |= ADC_CR_ADCAL;
	while ((ADC1->CR & ADC_CR_ADCAL) != 0);
//	cal_factor = (uint8_t)(ADC1->DR & 0x7FU);

	// 5. Select channel and sampling time
	    ADC1->CHSELR = ADC_CHSELR_CHSEL1;     // Channel 1 (PA1)
	    ADC1->SMPR  |= ADC_SMPR_SMP_2;

	    ADC1->ISR |= ADC_ISR_ADRDY;           // Clear ADRDY flag
		ADC1->CR  |= ADC_CR_ADEN;             // Enable ADC
		while ((ADC1->ISR & ADC_ISR_ADRDY) == 0);
	//	may need to change adc resolution?
}

uint16_t myADC_read_pot() {


//	Start ADC conversions
	ADC1->CR |= ADC_CR_ADSTART;

//	wait until done conversion
	while ((ADC1->ISR & ADC_ISR_EOC) == 0);

//	ret data
	return (uint16_t)ADC1->DR;
}

//void myADC_disable() {
//	//	disable ADC when done
//	ADC1->CR |= ADC_CR_ADSTP;
//	while(ADC1->CR && ADC_CR_ADSTART =1);
//	ADC_CR_ADDIS = 1;
//}

uint16_t calculate_Res(uint16_t raw_val) {
    Res = (uint16_t)(((uint32_t)raw_val * 5000U) / 4095U);
    return Res;
}

void calculate_voltage(uint16_t raw_val) {
    uint16_t voltage_bigpart = (uint16_t)(((uint32_t)raw_val*3.3) / 4095U);
    uint16_t voltage_smallpart = (uint16_t)(((uint32_t)raw_val*3.3)*100 / 4095U) - voltage_bigpart * 100;

    if (debug){
    	trace_printf("voltage: %u.%u\n", voltage_bigpart, voltage_smallpart);
    }
}

void myDAC_Init() {

	//	enable related clocks (other already enabled)
	RCC->APB1ENR |= RCC_APB1ENR_DACEN;


//	configure PA4 to be analog
	GPIOA->MODER |= GPIO_MODER_MODER4;
	GPIOA->PUPDR &= ~GPIO_PUPDR_PUPDR4;

	//enable buff
	DAC1->CR &= ~(DAC_CR_BOFF1 | DAC_CR_TEN1);

	//	enable channel EN1
	DAC1->CR |= DAC_CR_EN1;
}

void myDAC_Write(uint16_t raw_val) {
    // Write 12-bit right-aligned value (0 to 4095) into Data Holding Register
    DAC1->DHR12R1 = (raw_val & 0x0FFFU);
}

//
// LED Display Functions
//


void refresh_OLED( void )
{
    // Buffer size = at most 16 characters per PAGE + terminating '\0'
    unsigned char Buffer[17];

    snprintf( Buffer, sizeof( Buffer ), "R: %5u Ohms", Res );
    /* Buffer now contains your character ASCII codes for LED Display
       - select PAGE (LED Display line) and set starting SEG (column)
       - for each c = ASCII code = Buffer[0], Buffer[1], ...,
           send 8 bytes in Characters[c][0-7] to LED Display
    */

    int page = 2;
	oled_Write_Cmd(0xB0 + page); //Set page address
	oled_Write_Cmd(0x02); //Start from segment 2 (set lower half)
	oled_Write_Cmd(0x10); //Start from segment 2 (set upper half)

	//dont need to specify the segment were writing to. the display automatically does this so it starts at 0 and goes to 128
	for(int c = 0; Buffer[c] != '\0'; c++){
		for(int x = 0; x < 8; x++){
			oled_Write_Data(Characters[Buffer[c]][x]); //fill all 128 columns in the current page with 0x00 (all pixels off)
		}
	}


    snprintf( Buffer, sizeof( Buffer ), "F: %5u Hz", Freq );
    /* Buffer now contains your character ASCII codes for LED Display
       - select PAGE (LED Display line) and set starting SEG (column)
       - for each c = ASCII code = Buffer[0], Buffer[1], ...,
           send 8 bytes in Characters[c][0-7] to LED Display
    */

    page = 3;
	oled_Write_Cmd(0xB0 + page); //Set page address
	oled_Write_Cmd(0x02); //Start from segment 2 (set lower half)
	oled_Write_Cmd(0x10); //Start from segment 2 (set upper half)

	//dont need to specify the segment were writing to. the display automatically does this so it starts at 0 and goes to 128
	for(int c = 0; Buffer[c] != '\0'; c++){
		for(int x = 0; x < 8; x++){
			oled_Write_Data(Characters[Buffer[c]][x]); //fill all 128 columns in the current page with 0x00 (all pixels off)
		}
	}


	/* Wait for ~100 ms (for example) to get ~10 frames/sec refresh rate
       - You should use TIM3 to implement this delay (e.g., via polling)
    */
	TIM3->CNT = 0;
	TIM3->SR &= ~TIM_SR_UIF;

	TIM3->CR1 |= TIM_CR1_CEN;

	while ((TIM3->SR & TIM_SR_UIF) == 0);

	TIM3->SR &= ~TIM_SR_UIF;

}


void oled_Write_Cmd( unsigned char cmd )
{
    // make PB8 = CS# = 1
	GPIOB->BSRR = GPIO_BSRR_BS_8;

    // make PB9 = D/C# = 0
	GPIOB->BSRR = GPIO_BSRR_BR_9;

    // make PB8 = CS# = 0
	GPIOB->BSRR = GPIO_BSRR_BR_8;

    oled_Write( cmd );

    // make PB8 = CS# = 1
	GPIOB->BSRR = GPIO_BSRR_BS_8;
}

void oled_Write_Data( unsigned char data )
{
    // make PB8 = CS# = 1
	GPIOB->BSRR = GPIO_BSRR_BS_8;

    // make PB9 = D/C# = 1
	GPIOB->BSRR = GPIO_BSRR_BS_9;

    // make PB8 = CS# = 0
	GPIOB->BSRR = GPIO_BSRR_BR_8;
    oled_Write( data );

    // make PB8 = CS# = 1
	GPIOB->BSRR = GPIO_BSRR_BS_8;
}

void oled_Write( unsigned char Value )
{

    /* Wait until SPI2 is ready for writing (TXE = 1 in SPI2_SR) */
	while((SPI2->SR & SPI_SR_TXE) == 0);


    /* Send one 8-bit character:
       - This function also sets BIDIOE = 1 in SPI2_CR1
    */
    HAL_SPI_Transmit( &SPI_Handle, &Value, 1, HAL_MAX_DELAY );


    /* Wait until transmission is complete (TXE = 1 in SPI2_SR) */
	while((SPI2->SR & SPI_SR_TXE) ==0);

}


void oled_config( void )
{

// Don't forget to enable GPIOB clock in RCC
// Don't forget to configure PB13/PB15 as AF0
// Don't forget to enable SPI2 clock in RCC
	RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;

    SPI_Handle.Instance = SPI2;

    SPI_Handle.Init.Direction = SPI_DIRECTION_1LINE;
    SPI_Handle.Init.Mode = SPI_MODE_MASTER;
    SPI_Handle.Init.DataSize = SPI_DATASIZE_8BIT;
    SPI_Handle.Init.CLKPolarity = SPI_POLARITY_LOW;
    SPI_Handle.Init.CLKPhase = SPI_PHASE_1EDGE;
    SPI_Handle.Init.NSS = SPI_NSS_SOFT;
    SPI_Handle.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_256;
    SPI_Handle.Init.FirstBit = SPI_FIRSTBIT_MSB;
    SPI_Handle.Init.CRCPolynomial = 7;

//
// Initialize the SPI interface
//
    HAL_SPI_Init( &SPI_Handle );

//
// Enable the SPI
//
    __HAL_SPI_ENABLE( &SPI_Handle );


    /* Reset LED Display (RES# = PB11):
       - make pin PB11 = 0, wait for a few ms
       - make pin PB11 = 1, wait for a few ms
    */

    GPIOB->BSRR = GPIO_BSRR_BR_11;
    for (volatile uint32_t d = 0; d < 240000; d++); //short busy wait to reset delay
//
    GPIOB->BSRR = GPIO_BSRR_BS_11;

    for (volatile uint32_t d = 0; d < 240000; d++);  //short busy wait to reset delay

//
// Send initialization commands to LED Display
//
    for ( unsigned int i = 0; i < sizeof( oled_init_cmds ); i++ )
    {
        oled_Write_Cmd( oled_init_cmds[i] );
    }


    /* Fill LED Display data memory (GDDRAM) with zeros:
       - for each PAGE = 0, 1, ..., 7
           set starting SEG = 0
           call oled_Write_Data( 0x00 ) 128 times
    */

    for(int page = 0; page < 8; page++){

    	oled_Write_Cmd(0xB0 + page); //Set page address
    	oled_Write_Cmd(0x02); //Start from segment 2 (set lower half)
    	oled_Write_Cmd(0x10); //Start from segment 2 (set upper half)

    	//dont need to specify the segment were writing to. the display automatically does this so it starts at 0 and goes to 128
    	for(int seg = 0; seg < 128; seg++){
    		oled_Write_Data(0x00); //fill all 128 columns in the current page with 0x00 (all pixels off)
    	}
    }
}



#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------
