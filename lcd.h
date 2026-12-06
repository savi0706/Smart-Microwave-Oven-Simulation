/**
 * @file lcd.h
 * @brief 16x2 HD44780 Character LCD driver interface (8-bit parallel mode).
 */

#ifndef LCD_H
#define LCD_H

#include <stdint.h>

/**
 * @brief Initialize the 16x2 LCD in 8-bit mode, 2 lines, 5x8 font.
 */
void lcd_init(void);

/**
 * @brief Clear the LCD screen and return cursor to home (0,0).
 */
void lcd_clear(void);

/**
 * @brief Set the cursor position.
 * @param row Row index (0 for top line, 1 for bottom line).
 * @param col Column index (0 to 15).
 */
void lcd_set_cursor(uint8_t row, uint8_t col);

/**
 * @brief Write a single character at the current cursor position.
 * @param ch ASCII character to display.
 */
void lcd_write_char(char ch);

/**
 * @brief Write a null-terminated string at the current cursor position.
 * @param str Pointer to null-terminated string.
 */
void lcd_write_string(const char *str);

/**
 * @brief Clear a specific row and write a string starting at column 0.
 * @param row Row index (0 or 1).
 * @param str Pointer to null-terminated string (truncated at 16 chars).
 */
void lcd_print_line(uint8_t row, const char *str);

#endif /* LCD_H */
