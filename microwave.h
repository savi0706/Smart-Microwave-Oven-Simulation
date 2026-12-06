/**
 * @file microwave.h
 * @brief Finite State Machine (FSM) and application controller for Smart Microwave.
 */

#ifndef MICROWAVE_H
#define MICROWAVE_H

#include <stdint.h>
#include <stdbool.h>
#include "input_validation.h"

typedef enum {
    STATE_IDLE = 0,
    STATE_FOOD_SELECTION,
    STATE_PARAMETER_INPUT,
    STATE_CALCULATING_TIME,
    STATE_READY,
    STATE_HEATING,
    STATE_PAUSED,
    STATE_COMPLETED,
    STATE_DOOR_OPEN,
    STATE_ERROR
} MicrowaveState_t;

typedef enum {
    PARAM_STEP_WEIGHT = 0,
    PARAM_STEP_CONDITION,
    PARAM_STEP_TARGET_TEMP,
    PARAM_STEP_POWER
} ParamStep_t;

typedef struct {
    MicrowaveState_t state;
    MicrowaveState_t return_state;
    MicrowaveState_t error_return_state;
    ParamStep_t      param_step;
    MicrowaveParams_t params;
    uint16_t         numeric_buffer;
    uint8_t          digit_count;
    uint16_t         calculated_time_s;
    bool             door_open;
    bool             magnetron_on;
    uint8_t          beep_ticks_remaining;
    char             error_msg[17];
    bool             display_dirty;
} MicrowaveContext_t;

/**
 * @brief Initialize the microwave controller, parameters, and LCD welcome screen.
 */
void microwave_init(void);

/**
 * @brief Periodic 10 ms update task: checks door safety interlock, handles
 *        key events, updates countdown timer, and refreshes LCD.
 * @param key_event Key event from keypad_get_key_event() (or KEY_NONE).
 * @param door_open Current state of door interlock switch (true = open).
 */
void microwave_task_10ms(char key_event, bool door_open);

/**
 * @brief Attempt to start heating (enforces valid parameters and closed door).
 * @return true if heating started, false if blocked by safety/validation.
 */
bool microwave_start_heating(void);

/**
 * @brief Get read-only pointer to current microwave context (for testing/telemetry).
 */
const MicrowaveContext_t *microwave_get_context(void);

#endif /* MICROWAVE_H */
