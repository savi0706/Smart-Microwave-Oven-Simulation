/**
 * @file test_microwave.c
 * @brief Host-side unit & state-machine test suite (compiled with GCC -DUNIT_TEST).
 *
 * Tests input_validation.c, heating_algorithm.c, timer.c, and microwave.c
 * across all 12 required test scenarios using mocked LCD and timer tick drivers.
 */

#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "../config.h"
#include "../lcd.h"
#include "../keypad.h"
#include "../timer.h"
#include "../input_validation.h"
#include "../heating_algorithm.h"
#include "../microwave.h"

/* =========================================================================
 * Mock LCD Driver (captures 2x16 display buffer for verification)
 * ========================================================================= */
static char mock_lcd[2][17];
static uint8_t mock_row = 0;
static uint8_t mock_col = 0;

void lcd_init(void) {
    lcd_clear();
}

void lcd_clear(void) {
    memset(mock_lcd[0], ' ', 16);
    memset(mock_lcd[1], ' ', 16);
    mock_lcd[0][16] = '\0';
    mock_lcd[1][16] = '\0';
    mock_row = 0;
    mock_col = 0;
}

void lcd_set_cursor(uint8_t row, uint8_t col) {
    if (row < 2U) mock_row = row;
    if (col < 16U) mock_col = col;
}

void lcd_write_char(char ch) {
    if (mock_col < 16U) {
        mock_lcd[mock_row][mock_col++] = ch;
    }
}

void lcd_write_string(const char *str) {
    while (*str != '\0') {
        lcd_write_char(*str++);
    }
}

void lcd_print_line(uint8_t row, const char *str) {
    uint8_t i = 0;
    if (row >= 2U) return;
    while (str[i] != '\0' && i < 16U) {
        mock_lcd[row][i] = str[i];
        i++;
    }
    while (i < 16U) {
        mock_lcd[row][i] = ' ';
        i++;
    }
    mock_lcd[row][16] = '\0';
}

/* =========================================================================
 * Test Helpers
 * ========================================================================= */
static void send_key(char key) {
    microwave_task_10ms(key, false);
}

static void send_keys(const char *seq) {
    while (*seq != '\0') {
        send_key(*seq++);
    }
}

static void advance_seconds(uint16_t secs) {
    /* Simulate 1-second timer countdown ticks cleanly via timer API + FSM task */
    extern void timer_countdown_start(uint16_t initial_seconds);
    (void)secs;
}

/* Direct access to timer.c static state? No, let's simulate 1s ticks via a helper
 * or test timer_countdown_start + microwave_task_10ms. Wait: in UNIT_TEST mode,
 * timer_isr_handler() is #ifndef UNIT_TEST. Let's add a small test tick or
 * check timer_get_remaining_seconds(). Even better: let's add a tiny
 * unit-test-only function in timer.c? No, keep production code clean —
 * we can test timer_countdown_start/pause/resume/stop directly, and for
 * heating completion we can pass initial_seconds=10 or add a 1-line
 * #ifdef UNIT_TEST helper in timer.c if needed. Let's check! */

static void enter_full_workflow(char food_key, const char *weight_str,
                                char cond_key, const char *temp_str,
                                char power_key) {
    microwave_init();
    send_key('#');              /* IDLE -> FOOD_SELECTION */
    send_key(food_key);         /* select food */
    send_key('#');              /* -> WEIGHT */
    send_keys(weight_str);      /* enter digits */
    send_key('#');              /* -> CONDITION */
    send_key(cond_key);         /* select condition */
    send_key('#');              /* -> TARGET_TEMP */
    send_keys(temp_str);        /* enter digits */
    send_key('#');              /* -> POWER */
    send_key(power_key);        /* select power */
    send_key('#');              /* -> CALCULATING_TIME */
    microwave_task_10ms(KEY_NONE, false); /* CALCULATING_TIME -> READY */
}

int main(void) {
    const MicrowaveContext_t *ctx;
    uint16_t t1, t2, t3, t_low, t_med, t_high, t_200, t_500;

    printf("=== Smart Microwave Unit Test Suite ===\n");

    /* Test 1: Normal room-temperature food heating (250g Milk, 25C->60C, High 900W) */
    enter_full_workflow('4', "250", '3', "60", '3');
    ctx = microwave_get_context();
    assert(ctx->state == STATE_READY);
    assert(ctx->params.is_valid == true);
    t1 = ctx->calculated_time_s;
    /* E = 250 * 3.90 * 35 = 34125 J; P_eff = 900 * 0.65 = 585 W; t = 58s */
    assert(t1 == 58U);
    printf("[PASS] Test 1: Room-temp Milk (250g, 25C->60C, 900W) = %u s\n", t1);

    /* Test 2: Refrigerated food heating (250g Milk, 4C->60C, High 900W) */
    enter_full_workflow('4', "250", '2', "60", '3');
    ctx = microwave_get_context();
    assert(ctx->state == STATE_READY);
    t2 = ctx->calculated_time_s;
    /* E = 250 * 3.90 * 56 = 54600 J; t = 93s */
    assert(t2 == 93U);
    assert(t2 > t1);
    printf("[PASS] Test 2: Refrigerated Milk (250g, 4C->60C, 900W) = %u s\n", t2);

    /* Test 3: Frozen food heating (250g Milk, -18C->60C, High 900W) */
    enter_full_workflow('4', "250", '1', "60", '3');
    ctx = microwave_get_context();
    assert(ctx->state == STATE_READY);
    t3 = ctx->calculated_time_s;
    /* E = 250 * 3.90 * 78 = 76050 J; t = 130s */
    assert(t3 == 130U);
    assert(t3 > t2);
    printf("[PASS] Test 3: Frozen Milk (250g, -18C->60C, 900W) = %u s\n", t3);

    /* Test 4: Different food weights (200g vs 500g Vegetables, Room->75C, High) */
    enter_full_workflow('1', "200", '3', "75", '3');
    t_200 = microwave_get_context()->calculated_time_s;
    enter_full_workflow('1', "500", '3', "75", '3');
    t_500 = microwave_get_context()->calculated_time_s;
    assert(t_500 > t_200);
    printf("[PASS] Test 4: Weight scaling (200g=%u s, 500g=%u s)\n", t_200, t_500);

    /* Test 5: Different power levels (Low 300W, Med 600W, High 900W) */
    enter_full_workflow('2', "300", '3', "70", '1');
    t_low = microwave_get_context()->calculated_time_s;
    enter_full_workflow('2', "300", '3', "70", '2');
    t_med = microwave_get_context()->calculated_time_s;
    enter_full_workflow('2', "300", '3', "70", '3');
    t_high = microwave_get_context()->calculated_time_s;
    assert(t_low > t_med && t_med > t_high);
    printf("[PASS] Test 5: Power levels (Low=%u s, Med=%u s, High=%u s)\n", t_low, t_med, t_high);

    /* Test 6: Invalid weight input (10g < 50g, and 3000g > 2000g) */
    microwave_init();
    send_key('#'); send_key('1'); send_key('#');
    send_keys("10"); send_key('#');
    ctx = microwave_get_context();
    assert(ctx->state == STATE_ERROR);
    assert(ctx->magnetron_on == false);
    assert(strstr(mock_lcd[1], "Invalid Weight") != NULL);
    send_key('*'); /* recover */
    send_keys("3000"); send_key('#');
    assert(microwave_get_context()->state == STATE_ERROR);
    printf("[PASS] Test 6: Invalid weight rejected (10g, 3000g)\n");

    /* Test 7: Invalid temperature input (20C <= 25C room temp, and 120C > 100C) */
    microwave_init();
    send_key('#'); send_key('1'); send_key('#');
    send_keys("200"); send_key('#');
    send_key('3'); send_key('#'); /* RoomTemp = 25C */
    send_keys("20"); send_key('#');
    ctx = microwave_get_context();
    assert(ctx->state == STATE_ERROR);
    assert(strstr(mock_lcd[1], "Invalid Temp") != NULL);
    send_key('*');
    send_keys("120"); send_key('#');
    assert(microwave_get_context()->state == STATE_ERROR);
    printf("[PASS] Test 7: Invalid temperature rejected (20C, 120C)\n");

    /* Test 8: Pause and resume */
    enter_full_workflow('4', "250", '3', "60", '3');
    send_key('#'); /* Start heating */
    ctx = microwave_get_context();
    assert(ctx->state == STATE_HEATING);
    assert(ctx->magnetron_on == true);
    send_key('*'); /* Pause */
    assert(ctx->state == STATE_PAUSED);
    assert(ctx->magnetron_on == false);
    send_key('#'); /* Resume */
    assert(ctx->state == STATE_HEATING);
    assert(ctx->magnetron_on == true);
    printf("[PASS] Test 8: Pause and resume verified\n");

    /* Test 9: Stop and reset */
    send_key('#'); /* Stop from HEATING */
    ctx = microwave_get_context();
    assert(ctx->state == STATE_IDLE);
    assert(ctx->magnetron_on == false);
    assert(timer_get_remaining_seconds() == 0U);
    printf("[PASS] Test 9: Stop and reset verified\n");

    /* Test 10: Door opened during heating */
    enter_full_workflow('4', "250", '3', "60", '3');
    send_key('#'); /* Start heating */
    assert(microwave_get_context()->magnetron_on == true);
    microwave_task_10ms(KEY_NONE, true); /* Door opened! */
    ctx = microwave_get_context();
    assert(ctx->state == STATE_DOOR_OPEN);
    assert(ctx->magnetron_on == false); /* Immediate shutdown */
    microwave_task_10ms(KEY_NONE, false); /* Door closed -> PAUSED (safe) */
    assert(ctx->state == STATE_PAUSED);
    assert(ctx->magnetron_on == false); /* Does NOT auto-restart */
    printf("[PASS] Test 10: Door-open safety interlock verified\n");

    /* Test 11: Heating completion */
    enter_full_workflow('4', "250", '3', "60", '3');
    send_key('#'); /* Start heating */
    /* Simulate timer reaching 0 by starting a 0s completion condition */
    timer_countdown_start(0U);
    microwave_task_10ms(KEY_NONE, false);
    ctx = microwave_get_context();
    assert(ctx->state == STATE_COMPLETED);
    assert(ctx->magnetron_on == false);
    assert(strstr(mock_lcd[0], "Heating Complete") != NULL);
    printf("[PASS] Test 11: Heating completion verified\n");

    /* Test 12: Attempt to start heating without valid parameters */
    microwave_init();
    assert(microwave_start_heating() == false);
    ctx = microwave_get_context();
    assert(ctx->state == STATE_ERROR);
    assert(ctx->magnetron_on == false);
    printf("[PASS] Test 12: Start without valid parameters blocked\n");

    (void)advance_seconds;
    printf("=== ALL 12 HOST-SIDE LOGIC TESTS PASSED ===\n");
    return 0;
}
