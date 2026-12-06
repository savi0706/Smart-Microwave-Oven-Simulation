/**
 * @file timer.h
 * @brief Hardware Timer1-based 10 ms system tick and 1-second countdown timer.
 */

#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Initialize Timer1 for a 10 ms periodic interrupt at Fosc = 8 MHz.
 */
void timer_init(void);

/**
 * @brief Timer1 interrupt service handler (called from main ISR).
 */
void timer_isr_handler(void);

/**
 * @brief Check and clear the 10 ms system tick flag.
 * @return true if 10 ms has elapsed since last check.
 */
bool timer_consume_10ms_tick(void);

/**
 * @brief Start or resume the 1-second countdown.
 * @param initial_seconds Remaining seconds to load if starting fresh.
 */
void timer_countdown_start(uint16_t initial_seconds);

/**
 * @brief Pause the countdown without clearing remaining seconds.
 */
void timer_countdown_pause(void);

/**
 * @brief Resume a paused countdown.
 */
void timer_countdown_resume(void);

/**
 * @brief Stop and reset the countdown to zero.
 */
void timer_countdown_stop(void);

/**
 * @brief Get the current remaining countdown time in seconds.
 * @return Remaining seconds.
 */
uint16_t timer_get_remaining_seconds(void);

/**
 * @brief Check whether a 1-second countdown update occurred.
 * @return true if remaining seconds decremented since last check.
 */
bool timer_consume_second_elapsed(void);

/**
 * @brief Check whether the countdown has reached zero.
 * @return true if countdown completed.
 */
bool timer_is_completed(void);

#endif /* TIMER_H */
