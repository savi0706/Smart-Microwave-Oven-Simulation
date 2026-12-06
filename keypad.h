/**
 * @file keypad.h
 * @brief 3x4 Matrix Keypad driver interface for PICGenios (PIC16F877A).
 */

#ifndef KEYPAD_H
#define KEYPAD_H

#include <stdint.h>

#define KEY_NONE    '\0'
#define KEY_STAR    '*'
#define KEY_HASH    '#'

/**
 * @brief Initialize keypad column pins (RB0..RB2) as outputs.
 */
void keypad_init(void);

/**
 * @brief Scan the 3x4 matrix keypad and return the currently pressed key.
 *        Does not block; returns KEY_NONE if no key is pressed.
 * @return ASCII character ('0'-'9', '*', '#') or KEY_NONE.
 */
char keypad_scan_raw(void);

/**
 * @brief Debounced key-press detector. Must be called periodically (e.g. every 10 ms).
 * @return Newly pressed key on rising edge (press event), or KEY_NONE.
 */
char keypad_get_key_event(void);

#endif /* KEYPAD_H */
