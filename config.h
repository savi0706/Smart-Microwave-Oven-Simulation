/**
 * @file config.h
 * @brief Hardware configuration, oscillator settings, and pin definitions
 *        for the Smart Microwave Oven Simulation on PIC16F877A (PICGenios).
 */

#ifndef CONFIG_H
#define CONFIG_H

#ifdef UNIT_TEST
/* Host-side unit testing stubs (compiled with GCC, not XC8) */
#include <stdint.h>
#include <stdbool.h>
#define _XTAL_FREQ 8000000UL
#else
#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

/* PIC16F877A Configuration Bits for 8 MHz HS Crystal */
#pragma config FOSC = HS        /* High-Speed Crystal/Resonator (8 MHz) */
#pragma config WDTE = OFF       /* Watchdog Timer disabled */
#pragma config PWRTE = ON       /* Power-up Timer enabled */
#pragma config BOREN = ON       /* Brown-out Reset enabled */
#pragma config LVP = OFF        /* Low-Voltage Programming disabled (frees RB3) */
#pragma config CPD = OFF        /* Data EEPROM Memory Code Protection off */
#pragma config WRT = OFF        /* Flash Program Memory Write Protection off */
#pragma config CP = OFF         /* Flash Program Memory Code Protection off */

#define _XTAL_FREQ 8000000UL
#endif

/* =========================================================================
 * Pin Mapping (PICSimLab PICGenios Board - PIC16F877A)
 * ========================================================================= */

/* 16x2 Character LCD (HD44780, 8-bit mode) */
#define LCD_RS_PIN          PORTEbits.RE2
#define LCD_RS_TRIS         TRISEbits.TRISE2
#define LCD_EN_PIN          PORTEbits.RE1
#define LCD_EN_TRIS         TRISEbits.TRISE1
#define LCD_DATA_PORT       PORTD
#define LCD_DATA_TRIS       TRISD

/* 3x4 Matrix Keypad (Columns: RB0..RB2, Rows: RD0..RD3) */
#define KEYPAD_COL_PORT     PORTB
#define KEYPAD_COL_TRIS     TRISB
#define KEYPAD_ROW_PORT     PORTD
#define KEYPAD_ROW_TRIS     TRISD

/* Simulated Magnetron Indicator (PICGenios Relay 1 / LED on RC0) */
#define MAGNETRON_PIN       PORTCbits.RC0
#define MAGNETRON_TRIS      TRISCbits.TRISC0

/* Completion / Alert Buzzer (PICGenios Buzzer on RC1) */
#define BUZZER_PIN          PORTCbits.RC1
#define BUZZER_TRIS         TRISCbits.TRISC1

/* Door Interlock Switch (RC2: 1 = Door Open, 0 = Door Closed) */
#define DOOR_SWITCH_PIN     PORTCbits.RC2
#define DOOR_SWITCH_TRIS    TRISCbits.TRISC2

/* Status Indicator LED (PICGenios Relay 2 / LED on RE0) */
#define STATUS_LED_PIN      PORTEbits.RE0
#define STATUS_LED_TRIS     TRISEbits.TRISE0

/* =========================================================================
 * Application Constants & Safety Limits
 * ========================================================================= */
#define WEIGHT_MIN_G            50U
#define WEIGHT_MAX_G            2000U
#define TEMP_TARGET_MIN_C       30
#define TEMP_TARGET_MAX_C       100
#define HEATING_TIME_MIN_S      10U
#define HEATING_TIME_MAX_S      1800U
#define EFFICIENCY_PERCENT      65U     /* 65% microwave energy transfer */

#endif /* CONFIG_H */
