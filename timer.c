/**
 * @file timer.c
 * @brief Hardware Timer1 implementation for 10 ms system tick and 1s countdown.
 *
 * Clock: Fosc = 8 MHz -> Fcy = 2 MHz -> Tcy = 0.5 us.
 * Timer1 Prescaler = 1:8 -> Tick = 4 us (250,000 Hz).
 * 10 ms = 2500 ticks -> Preload = 65536 - 2500 = 63036 (0xF63C).
 */

#include "config.h"
#include "timer.h"

#define TMR1_PRELOAD_H  0xF6U
#define TMR1_PRELOAD_L  0x3CU

static volatile bool tick_10ms_flag = false;
static volatile bool second_elapsed_flag = false;
static volatile bool countdown_active = false;
static volatile bool countdown_completed = false;
static volatile uint8_t subsecond_ticks = 0U;
static volatile uint16_t remaining_seconds = 0U;

#ifndef UNIT_TEST

void timer_init(void) {
    /* T1CON: Prescaler 1:8 (T1CKPS = 11), internal clock (TMR1CS = 0) */
    T1CON = 0x30U;
    TMR1H = TMR1_PRELOAD_H;
    TMR1L = TMR1_PRELOAD_L;

    PIR1bits.TMR1IF = 0;
    PIE1bits.TMR1IE = 1;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;

    T1CONbits.TMR1ON = 1;
}

void timer_isr_handler(void) {
    if (PIR1bits.TMR1IF) {
        PIR1bits.TMR1IF = 0;
        TMR1H = TMR1_PRELOAD_H;
        TMR1L = TMR1_PRELOAD_L;

        tick_10ms_flag = true;

        if (countdown_active && (remaining_seconds > 0U)) {
            subsecond_ticks++;
            if (subsecond_ticks >= 100U) { /* 100 * 10 ms = 1.00 s */
                subsecond_ticks = 0U;
                remaining_seconds--;
                second_elapsed_flag = true;
                if (remaining_seconds == 0U) {
                    countdown_active = false;
                    countdown_completed = true;
                }
            }
        }
    }
}

#endif /* !UNIT_TEST */

bool timer_consume_10ms_tick(void) {
    bool flag = tick_10ms_flag;
    tick_10ms_flag = false;
    return flag;
}

void timer_countdown_start(uint16_t initial_seconds) {
#ifndef UNIT_TEST
    PIE1bits.TMR1IE = 0;
#endif
    remaining_seconds = initial_seconds;
    subsecond_ticks = 0U;
    countdown_completed = (initial_seconds == 0U);
    countdown_active = (initial_seconds > 0U);
    second_elapsed_flag = false;
#ifndef UNIT_TEST
    PIE1bits.TMR1IE = 1;
#endif
}

void timer_countdown_pause(void) {
    countdown_active = false;
}

void timer_countdown_resume(void) {
    if (remaining_seconds > 0U) {
        countdown_active = true;
    }
}

void timer_countdown_stop(void) {
#ifndef UNIT_TEST
    PIE1bits.TMR1IE = 0;
#endif
    countdown_active = false;
    countdown_completed = false;
    remaining_seconds = 0U;
    subsecond_ticks = 0U;
    second_elapsed_flag = false;
#ifndef UNIT_TEST
    PIE1bits.TMR1IE = 1;
#endif
}

uint16_t timer_get_remaining_seconds(void) {
    uint16_t val;
#ifndef UNIT_TEST
    PIE1bits.TMR1IE = 0;
#endif
    val = remaining_seconds;
#ifndef UNIT_TEST
    PIE1bits.TMR1IE = 1;
#endif
    return val;
}

bool timer_consume_second_elapsed(void) {
    bool flag = second_elapsed_flag;
    second_elapsed_flag = false;
    return flag;
}

bool timer_is_completed(void) {
    return countdown_completed;
}
