/**
 * @file microwave.c
 * @brief Finite State Machine implementation for Smart Microwave Oven.
 */

#include <stdio.h>
#include <string.h>
#include "config.h"
#include "microwave.h"
#include "heating_algorithm.h"
#include "lcd.h"
#include "keypad.h"
#include "timer.h"

static MicrowaveContext_t ctx;

/* =========================================================================
 * Hardware Abstraction Helpers
 * ========================================================================= */
static void hw_set_magnetron(bool on) {
    ctx.magnetron_on = on;
#ifndef UNIT_TEST
    MAGNETRON_PIN = on ? 1U : 0U;
    STATUS_LED_PIN = on ? 1U : 0U;
#endif
}

static void hw_set_buzzer(bool on) {
#ifndef UNIT_TEST
    BUZZER_PIN = on ? 1U : 0U;
#else
    (void)on;
#endif
}

static void trigger_beep(uint8_t duration_10ms_ticks) {
    ctx.beep_ticks_remaining = duration_10ms_ticks;
    hw_set_buzzer(true);
}

static void format_mm_ss(uint16_t total_seconds, char *buf) {
    uint16_t mins = total_seconds / 60U;
    uint16_t secs = total_seconds % 60U;
    if (mins > 99U) {
        mins = 99U;
    }
    buf[0] = (char)('0' + (mins / 10U));
    buf[1] = (char)('0' + (mins % 10U));
    buf[2] = ':';
    buf[3] = (char)('0' + (secs / 10U));
    buf[4] = (char)('0' + (secs % 10U));
    buf[5] = '\0';
}

static void format_uint(uint16_t val, char *buf) {
    char tmp[6];
    uint8_t idx = 0U;
    uint8_t out = 0U;
    if (val == 0U) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    while ((val > 0U) && (idx < 5U)) {
        tmp[idx++] = (char)('0' + (val % 10U));
        val /= 10U;
    }
    while (idx > 0U) {
        buf[out++] = tmp[--idx];
    }
    buf[out] = '\0';
}

static void reset_params(void) {
    ctx.params.category = FOOD_VEGETABLES;
    ctx.params.weight_g = 0U;
    ctx.params.condition = COND_ROOM_TEMP;
    ctx.params.target_temp_c = 0;
    ctx.params.power_level = POWER_HIGH;
    ctx.params.is_valid = false;
    ctx.numeric_buffer = 0U;
    ctx.digit_count = 0U;
    ctx.calculated_time_s = 0U;
    ctx.param_step = PARAM_STEP_WEIGHT;
}

static void enter_error(const char *msg, MicrowaveState_t recover_state) {
    hw_set_magnetron(false);
    uint8_t i = 0U;
    while ((msg[i] != '\0') && (i < 16U)) {
        ctx.error_msg[i] = msg[i];
        i++;
    }
    ctx.error_msg[i] = '\0';
    ctx.error_return_state = recover_state;
    ctx.state = STATE_ERROR;
    ctx.display_dirty = true;
    trigger_beep(20U);
}

static void refresh_display(void) {
    char line0[17];
    char line1[17];
    char num_buf[8];
    char time_buf[6];

    if (!ctx.display_dirty) {
        return;
    }
    ctx.display_dirty = false;

    switch (ctx.state) {
        case STATE_IDLE:
            lcd_print_line(0U, "Smart Microwave");
            lcd_print_line(1U, "Press # to Start");
            break;

        case STATE_FOOD_SELECTION:
            lcd_print_line(0U, "Food (1-5) #=OK");
            snprintf(line1, sizeof(line1), "%u:%s",
                     (unsigned)((uint8_t)ctx.params.category + 1U),
                     heating_get_food_name(ctx.params.category));
            lcd_print_line(1U, line1);
            break;

        case STATE_PARAMETER_INPUT:
            switch (ctx.param_step) {
                case PARAM_STEP_WEIGHT:
                    lcd_print_line(0U, "Weight 50-2000g");
                    if (ctx.digit_count == 0U) {
                        lcd_print_line(1U, "Enter g: _  #=OK");
                    } else {
                        format_uint(ctx.numeric_buffer, num_buf);
                        snprintf(line1, sizeof(line1), "Mass: %sg", num_buf);
                        lcd_print_line(1U, line1);
                    }
                    break;

                case PARAM_STEP_CONDITION:
                    lcd_print_line(0U, "Init Temp (1-3)");
                    snprintf(line1, sizeof(line1), "%u:%s",
                             (unsigned)((uint8_t)ctx.params.condition + 1U),
                             heating_get_condition_name(ctx.params.condition));
                    lcd_print_line(1U, line1);
                    break;

                case PARAM_STEP_TARGET_TEMP:
                    lcd_print_line(0U, "Target T 30-100C");
                    if (ctx.digit_count == 0U) {
                        lcd_print_line(1U, "Enter C: _  #=OK");
                    } else {
                        format_uint(ctx.numeric_buffer, num_buf);
                        snprintf(line1, sizeof(line1), "Target: %s C", num_buf);
                        lcd_print_line(1U, line1);
                    }
                    break;

                case PARAM_STEP_POWER:
                    lcd_print_line(0U, "Power (1-3) #=OK");
                    snprintf(line1, sizeof(line1), "%u:%s",
                             (unsigned)((uint8_t)ctx.params.power_level + 1U),
                             heating_get_power_name(ctx.params.power_level));
                    lcd_print_line(1U, line1);
                    break;
            }
            break;

        case STATE_CALCULATING_TIME:
            lcd_print_line(0U, "Calculating...");
            lcd_print_line(1U, "Please wait");
            break;

        case STATE_READY:
            format_mm_ss(ctx.calculated_time_s, time_buf);
            snprintf(line0, sizeof(line0), "Ready  %s", time_buf);
            lcd_print_line(0U, line0);
            lcd_print_line(1U, "#:Start  *:Reset");
            break;

        case STATE_HEATING:
            format_mm_ss(timer_get_remaining_seconds(), time_buf);
            snprintf(line0, sizeof(line0), "HEATING  %s", time_buf);
            lcd_print_line(0U, line0);
            lcd_print_line(1U, "*:Pause  #:Stop");
            break;

        case STATE_PAUSED:
            format_mm_ss(timer_get_remaining_seconds(), time_buf);
            snprintf(line0, sizeof(line0), "PAUSED   %s", time_buf);
            lcd_print_line(0U, line0);
            lcd_print_line(1U, "#:Resume *:Stop");
            break;

        case STATE_COMPLETED:
            lcd_print_line(0U, "Heating Complete");
            lcd_print_line(1U, "Press * or #");
            break;

        case STATE_DOOR_OPEN:
            lcd_print_line(0U, "! DOOR OPEN !");
            lcd_print_line(1U, "Close to cont.");
            break;

        case STATE_ERROR:
            lcd_print_line(0U, "ERROR:");
            lcd_print_line(1U, ctx.error_msg);
            break;
    }
}

void microwave_init(void) {
    memset(&ctx, 0, sizeof(ctx));
    reset_params();
    ctx.state = STATE_IDLE;
    ctx.return_state = STATE_IDLE;
    ctx.error_return_state = STATE_IDLE;
    ctx.display_dirty = true;
    hw_set_magnetron(false);
    hw_set_buzzer(false);
    lcd_init();
    refresh_display();
}

bool microwave_start_heating(void) {
    if (ctx.door_open) {
        hw_set_magnetron(false);
        ctx.return_state = ctx.state;
        ctx.state = STATE_DOOR_OPEN;
        ctx.display_dirty = true;
        return false;
    }
    if (!ctx.params.is_valid || (validate_all_params(&ctx.params) != VALID_OK)) {
        enter_error("No Valid Params", STATE_IDLE);
        return false;
    }
    if (ctx.calculated_time_s < HEATING_TIME_MIN_S) {
        enter_error("Invalid Time", STATE_IDLE);
        return false;
    }

    timer_countdown_start(ctx.calculated_time_s);
    hw_set_magnetron(true);
    ctx.state = STATE_HEATING;
    ctx.display_dirty = true;
    return true;
}

static void handle_key_idle(char key) {
    if (key == KEY_HASH) {
        reset_params();
        ctx.state = STATE_FOOD_SELECTION;
        ctx.display_dirty = true;
    }
}

static void handle_key_food_selection(char key) {
    if ((key >= '1') && (key <= '5')) {
        ctx.params.category = (FoodCategory_t)(key - '1');
        ctx.display_dirty = true;
    } else if (key == KEY_HASH) {
        ctx.param_step = PARAM_STEP_WEIGHT;
        ctx.numeric_buffer = 0U;
        ctx.digit_count = 0U;
        ctx.state = STATE_PARAMETER_INPUT;
        ctx.display_dirty = true;
    } else if (key == KEY_STAR) {
        ctx.state = STATE_IDLE;
        ctx.display_dirty = true;
    }
}

static void handle_key_parameter_input(char key) {
    switch (ctx.param_step) {
        case PARAM_STEP_WEIGHT:
            if ((key >= '0') && (key <= '9')) {
                if (ctx.digit_count < 4U) {
                    ctx.numeric_buffer = (uint16_t)(ctx.numeric_buffer * 10U + (uint16_t)(key - '0'));
                    ctx.digit_count++;
                    ctx.display_dirty = true;
                }
            } else if (key == KEY_STAR) {
                if (ctx.digit_count > 0U) {
                    ctx.numeric_buffer /= 10U;
                    ctx.digit_count--;
                } else {
                    ctx.state = STATE_FOOD_SELECTION;
                }
                ctx.display_dirty = true;
            } else if (key == KEY_HASH) {
                if ((ctx.digit_count == 0U) || !validate_weight(ctx.numeric_buffer)) {
                    ctx.numeric_buffer = 0U;
                    ctx.digit_count = 0U;
                    enter_error("Invalid Weight!", STATE_PARAMETER_INPUT);
                } else {
                    ctx.params.weight_g = ctx.numeric_buffer;
                    ctx.numeric_buffer = 0U;
                    ctx.digit_count = 0U;
                    ctx.param_step = PARAM_STEP_CONDITION;
                    ctx.display_dirty = true;
                }
            }
            break;

        case PARAM_STEP_CONDITION:
            if ((key >= '1') && (key <= '3')) {
                ctx.params.condition = (FoodCondition_t)(key - '1');
                ctx.display_dirty = true;
            } else if (key == KEY_STAR) {
                ctx.param_step = PARAM_STEP_WEIGHT;
                ctx.numeric_buffer = ctx.params.weight_g;
                ctx.digit_count = (ctx.params.weight_g > 0U) ? 1U : 0U;
                ctx.display_dirty = true;
            } else if (key == KEY_HASH) {
                ctx.param_step = PARAM_STEP_TARGET_TEMP;
                ctx.numeric_buffer = 0U;
                ctx.digit_count = 0U;
                ctx.display_dirty = true;
            }
            break;

        case PARAM_STEP_TARGET_TEMP:
            if ((key >= '0') && (key <= '9')) {
                if (ctx.digit_count < 3U) {
                    ctx.numeric_buffer = (uint16_t)(ctx.numeric_buffer * 10U + (uint16_t)(key - '0'));
                    ctx.digit_count++;
                    ctx.display_dirty = true;
                }
            } else if (key == KEY_STAR) {
                if (ctx.digit_count > 0U) {
                    ctx.numeric_buffer /= 10U;
                    ctx.digit_count--;
                } else {
                    ctx.param_step = PARAM_STEP_CONDITION;
                }
                ctx.display_dirty = true;
            } else if (key == KEY_HASH) {
                int16_t t_init = heating_get_initial_temp_c(ctx.params.condition);
                if ((ctx.digit_count == 0U) ||
                    !validate_target_temperature((int16_t)ctx.numeric_buffer, t_init)) {
                    ctx.numeric_buffer = 0U;
                    ctx.digit_count = 0U;
                    enter_error("Invalid Temp!", STATE_PARAMETER_INPUT);
                } else {
                    ctx.params.target_temp_c = (int16_t)ctx.numeric_buffer;
                    ctx.numeric_buffer = 0U;
                    ctx.digit_count = 0U;
                    ctx.param_step = PARAM_STEP_POWER;
                    ctx.display_dirty = true;
                }
            }
            break;

        case PARAM_STEP_POWER:
            if ((key >= '1') && (key <= '3')) {
                ctx.params.power_level = (PowerLevel_t)(key - '1');
                ctx.display_dirty = true;
            } else if (key == KEY_STAR) {
                ctx.param_step = PARAM_STEP_TARGET_TEMP;
                ctx.numeric_buffer = (uint16_t)ctx.params.target_temp_c;
                ctx.digit_count = (ctx.params.target_temp_c > 0) ? 1U : 0U;
                ctx.display_dirty = true;
            } else if (key == KEY_HASH) {
                ctx.state = STATE_CALCULATING_TIME;
                ctx.display_dirty = true;
            }
            break;
    }
}

void microwave_task_10ms(char key_event, bool door_open) {
    /* 1. Manage non-blocking buzzer timer */
    if (ctx.beep_ticks_remaining > 0U) {
        ctx.beep_ticks_remaining--;
        if (ctx.beep_ticks_remaining == 0U) {
            hw_set_buzzer(false);
        }
    }

    /* 2. Highest-priority Safety Interlock: Door-Open Detection */
    ctx.door_open = door_open;
    if (door_open) {
        hw_set_magnetron(false);
        if (ctx.state != STATE_DOOR_OPEN) {
            if (ctx.state == STATE_HEATING) {
                timer_countdown_pause();
                ctx.return_state = STATE_PAUSED;
            } else {
                ctx.return_state = ctx.state;
            }
            ctx.state = STATE_DOOR_OPEN;
            ctx.display_dirty = true;
            trigger_beep(15U);
        }
        refresh_display();
        return;
    } else if (ctx.state == STATE_DOOR_OPEN) {
        ctx.state = ctx.return_state;
        ctx.display_dirty = true;
    }

    /* 3. Handle key beep */
    if (key_event != KEY_NONE) {
        trigger_beep(3U);
    }

    /* 4. Execute state machine */
    switch (ctx.state) {
        case STATE_IDLE:
            if (key_event != KEY_NONE) {
                handle_key_idle(key_event);
            }
            break;

        case STATE_FOOD_SELECTION:
            if (key_event != KEY_NONE) {
                handle_key_food_selection(key_event);
            }
            break;

        case STATE_PARAMETER_INPUT:
            if (key_event != KEY_NONE) {
                handle_key_parameter_input(key_event);
            }
            break;

        case STATE_CALCULATING_TIME:
            if (heating_calculate_time_s(&ctx.params, &ctx.calculated_time_s)) {
                ctx.params.is_valid = true;
                ctx.state = STATE_READY;
            } else {
                ctx.params.is_valid = false;
                enter_error("Calc Failed!", STATE_IDLE);
            }
            ctx.display_dirty = true;
            break;

        case STATE_READY:
            if (key_event == KEY_HASH) {
                microwave_start_heating();
            } else if (key_event == KEY_STAR) {
                reset_params();
                ctx.state = STATE_IDLE;
                ctx.display_dirty = true;
            }
            break;

        case STATE_HEATING:
            if (timer_is_completed()) {
                hw_set_magnetron(false);
                ctx.state = STATE_COMPLETED;
                ctx.display_dirty = true;
                trigger_beep(50U);
            } else {
                if (timer_consume_second_elapsed()) {
                    ctx.display_dirty = true;
                }
                if (key_event == KEY_STAR) {
                    hw_set_magnetron(false);
                    timer_countdown_pause();
                    ctx.state = STATE_PAUSED;
                    ctx.display_dirty = true;
                } else if (key_event == KEY_HASH) {
                    hw_set_magnetron(false);
                    timer_countdown_stop();
                    reset_params();
                    ctx.state = STATE_IDLE;
                    ctx.display_dirty = true;
                }
            }
            break;

        case STATE_PAUSED:
            if (key_event == KEY_HASH) {
                if (ctx.params.is_valid && !ctx.door_open) {
                    timer_countdown_resume();
                    hw_set_magnetron(true);
                    ctx.state = STATE_HEATING;
                    ctx.display_dirty = true;
                } else {
                    enter_error("Cannot Resume", STATE_IDLE);
                }
            } else if (key_event == KEY_STAR) {
                timer_countdown_stop();
                reset_params();
                ctx.state = STATE_IDLE;
                ctx.display_dirty = true;
            }
            break;

        case STATE_COMPLETED:
            if ((key_event == KEY_STAR) || (key_event == KEY_HASH)) {
                reset_params();
                ctx.state = STATE_IDLE;
                ctx.display_dirty = true;
            }
            break;

        case STATE_ERROR:
            if ((key_event == KEY_STAR) || (key_event == KEY_HASH)) {
                ctx.state = ctx.error_return_state;
                ctx.display_dirty = true;
            }
            break;

        case STATE_DOOR_OPEN:
            /* Handled by top-level safety interlock above */
            break;
    }

    refresh_display();
}

const MicrowaveContext_t *microwave_get_context(void) {
    return &ctx;
}
