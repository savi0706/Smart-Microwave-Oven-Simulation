/**
 * @file main.c
 * @brief Entry point and interrupt service routine for Smart Microwave Oven.
 *
 * Target: PIC16F877A @ 8 MHz (PICSimLab PICGenios)
 * Compiler: Microchip XC8
 */

#include "config.h"
#include "lcd.h"
#include "keypad.h"
#include "timer.h"
#include "microwave.h"

#ifndef UNIT_TEST

void __interrupt() isr(void) {
    timer_isr_handler();
}

static void system_io_init(void) {
    /* Configure PORTA and PORTE as digital I/O (critical for RE1/RE2 LCD pins) */
    ADCON1 = 0x06U;

    /* Output pins: Magnetron (RC0), Buzzer (RC1), Status LED (RE0) */
    MAGNETRON_TRIS = 0;
    BUZZER_TRIS = 0;
    STATUS_LED_TRIS = 0;

    MAGNETRON_PIN = 0;
    BUZZER_PIN = 0;
    STATUS_LED_PIN = 0;

    /* Input pin: Door Interlock Switch (RC2: 1 = Open, 0 = Closed) */
    DOOR_SWITCH_TRIS = 1;
}

void main(void) {
    system_io_init();
    keypad_init();
    timer_init();
    microwave_init();

    while (1) {
        if (timer_consume_10ms_tick()) {
            char key = keypad_get_key_event();
            bool door_open = (DOOR_SWITCH_PIN != 0U);
            microwave_task_10ms(key, door_open);
        }
    }
}

#endif /* !UNIT_TEST */
