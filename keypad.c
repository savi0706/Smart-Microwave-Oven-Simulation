/**
 * @file keypad.c
 * @brief 3x4 Matrix Keypad driver implementation for PICGenios (PIC16F877A).
 *
 * Columns: RB0, RB1, RB2 (active LOW scan outputs).
 * Rows:    RD0, RD1, RD2, RD3 (inputs with external pull-ups on PICGenios).
 * Note: PORTD is shared with the LCD data bus, so TRISD is temporarily set
 *       to 0x0F during scanning and restored to 0x00 afterwards.
 */

#include "config.h"
#include "keypad.h"

#ifndef UNIT_TEST

static const char KEYPAD_MAP[4][3] = {
    {'1', '2', '3'},
    {'4', '5', '6'},
    {'7', '8', '9'},
    {'*', '0', '#'}
};

void keypad_init(void) {
    /* Configure RB0..RB2 as outputs, idle HIGH */
    KEYPAD_COL_TRIS &= (uint8_t)~0x07U;
    KEYPAD_COL_PORT |= 0x07U;
}

char keypad_scan_raw(void) {
    uint8_t col;
    uint8_t row_val;
    char detected = KEY_NONE;

    /* Set RD0..RD3 as inputs for row reading */
    KEYPAD_ROW_TRIS = 0x0FU;

    for (col = 0U; col < 3U; col++) {
        /* Drive all 3 columns HIGH, then pull active column LOW */
        KEYPAD_COL_PORT |= 0x07U;
        KEYPAD_COL_PORT &= (uint8_t)~(1U << col);
        __delay_us(10);

        row_val = KEYPAD_ROW_PORT & 0x0FU;
        if (row_val != 0x0FU) {
            uint8_t row;
            for (row = 0U; row < 4U; row++) {
                if ((row_val & (1U << row)) == 0U) {
                    detected = KEYPAD_MAP[row][col];
                    break;
                }
            }
            if (detected != KEY_NONE) {
                break;
            }
        }
    }

    /* Restore columns HIGH and PORTD as output for LCD */
    KEYPAD_COL_PORT |= 0x07U;
    KEYPAD_ROW_TRIS = 0x00U;

    return detected;
}

char keypad_get_key_event(void) {
    static char last_stable_key = KEY_NONE;
    static char candidate_key = KEY_NONE;
    static uint8_t debounce_count = 0U;

    char current = keypad_scan_raw();

    if (current != candidate_key) {
        candidate_key = current;
        debounce_count = 0U;
        return KEY_NONE;
    }

    if (debounce_count < 3U) { /* ~30 ms debounce at 10 ms tick */
        debounce_count++;
        return KEY_NONE;
    }

    if (candidate_key != last_stable_key) {
        last_stable_key = candidate_key;
        if (last_stable_key != KEY_NONE) {
            return last_stable_key;
        }
    }

    return KEY_NONE;
}

#endif /* !UNIT_TEST */
