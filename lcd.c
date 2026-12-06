/**
 * @file lcd.c
 * @brief 16x2 HD44780 Character LCD driver implementation for PIC16F877A.
 *
 * Uses PORTD (RD0..RD7) for 8-bit data, RE2 for RS, and RE1 for EN.
 * RW is tied to GND on the PICGenios board.
 */

#include "config.h"
#include "lcd.h"

#ifndef UNIT_TEST

static void lcd_pulse_enable(void) {
    LCD_EN_PIN = 1;
    __delay_us(2);
    LCD_EN_PIN = 0;
    __delay_us(50);
}

static void lcd_send_byte(uint8_t data, uint8_t is_data) {
    LCD_DATA_TRIS = 0x00;       /* Ensure PORTD is output before writing */
    LCD_RS_PIN = is_data ? 1 : 0;
    LCD_DATA_PORT = data;
    lcd_pulse_enable();
}

void lcd_init(void) {
    LCD_RS_TRIS = 0;
    LCD_EN_TRIS = 0;
    LCD_DATA_TRIS = 0x00;

    LCD_RS_PIN = 0;
    LCD_EN_PIN = 0;
    LCD_DATA_PORT = 0x00;

    __delay_ms(20);             /* Wait for LCD power-on stabilization */

    lcd_send_byte(0x38, 0);     /* 8-bit mode, 2 lines, 5x8 font */
    __delay_ms(5);
    lcd_send_byte(0x38, 0);
    __delay_us(150);
    lcd_send_byte(0x38, 0);

    lcd_send_byte(0x0C, 0);     /* Display ON, Cursor OFF, Blink OFF */
    lcd_clear();
    lcd_send_byte(0x06, 0);     /* Entry mode: increment cursor, no shift */
}

void lcd_clear(void) {
    lcd_send_byte(0x01, 0);
    __delay_ms(2);
}

void lcd_set_cursor(uint8_t row, uint8_t col) {
    uint8_t addr = (row == 0U) ? (0x80U + col) : (0xC0U + col);
    lcd_send_byte(addr, 0);
}

void lcd_write_char(char ch) {
    lcd_send_byte((uint8_t)ch, 1);
}

void lcd_write_string(const char *str) {
    while (*str != '\0') {
        lcd_write_char(*str);
        str++;
    }
}

void lcd_print_line(uint8_t row, const char *str) {
    uint8_t i = 0U;
    lcd_set_cursor(row, 0U);
    while ((str[i] != '\0') && (i < 16U)) {
        lcd_write_char(str[i]);
        i++;
    }
    while (i < 16U) {
        lcd_write_char(' ');
        i++;
    }
}

#endif /* !UNIT_TEST */
