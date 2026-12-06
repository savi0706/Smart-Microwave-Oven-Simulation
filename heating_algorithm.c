/**
 * @file heating_algorithm.c
 * @brief Integer-arithmetic energy-based heating-time estimation model.
 *
 * Model:
 *   E = m * c * (T_target - T_initial)
 *   P_eff = P_rated * (EFFICIENCY_PERCENT / 100)
 *   t = E / P_eff
 *
 * Using fixed-point scaling (c_x100 = c * 100):
 *   t = (m * c_x100 * delta_T) / (P_rated * EFFICIENCY_PERCENT)
 *
 * Max intermediate product:
 *   2000 g * 390 * 118 C = 92,040,000 (well within uint32_t max 4.29e9).
 */

#include "config.h"
#include "heating_algorithm.h"

/* Specific heat capacities in 0.01 J/(g*C) */
static const uint16_t SPECIFIC_HEAT_X100[FOOD_COUNT] = {
    380U,   /* Vegetables (~90% water) */
    280U,   /* Rice (cooked/moist starch) */
    320U,   /* Meat (~75% water) */
    390U,   /* Milk (dairy liquid) */
    300U    /* Other (general mixed food) */
};

/* Initial temperatures in degrees Celsius */
static const int16_t INITIAL_TEMP_C[COND_COUNT] = {
    -18,    /* Frozen */
    4,      /* Refrigerated */
    25      /* Room temperature */
};

/* Rated microwave power levels in Watts */
static const uint16_t POWER_WATTS[POWER_COUNT] = {
    300U,   /* Low */
    600U,   /* Medium */
    900U    /* High */
};

static const char * const FOOD_NAMES[FOOD_COUNT] = {
    "Vegetables",
    "Rice",
    "Meat",
    "Milk",
    "Other"
};

static const char * const CONDITION_NAMES[COND_COUNT] = {
    "Frozen",
    "Refrig",
    "RoomTemp"
};

static const char * const POWER_NAMES[POWER_COUNT] = {
    "Low 300W",
    "Med 600W",
    "High900W"
};

int16_t heating_get_initial_temp_c(FoodCondition_t condition) {
    if (!validate_condition(condition)) {
        return 25;
    }
    return INITIAL_TEMP_C[(uint8_t)condition];
}

uint16_t heating_get_specific_heat_x100(FoodCategory_t category) {
    if (!validate_food_category(category)) {
        return 300U;
    }
    return SPECIFIC_HEAT_X100[(uint8_t)category];
}

uint16_t heating_get_power_watts(PowerLevel_t power) {
    if (!validate_power_level(power)) {
        return 600U;
    }
    return POWER_WATTS[(uint8_t)power];
}

const char *heating_get_food_name(FoodCategory_t category) {
    if (!validate_food_category(category)) {
        return "Unknown";
    }
    return FOOD_NAMES[(uint8_t)category];
}

const char *heating_get_condition_name(FoodCondition_t condition) {
    if (!validate_condition(condition)) {
        return "Unknown";
    }
    return CONDITION_NAMES[(uint8_t)condition];
}

const char *heating_get_power_name(PowerLevel_t power) {
    if (!validate_power_level(power)) {
        return "Unknown";
    }
    return POWER_NAMES[(uint8_t)power];
}

bool heating_calculate_time_s(const MicrowaveParams_t *params, uint16_t *out_seconds) {
    int16_t t_init;
    uint16_t delta_t;
    uint16_t c_x100;
    uint16_t power_w;
    uint32_t energy_x100;
    uint32_t denom;
    uint32_t calc_s;

    if ((params == 0) || (out_seconds == 0)) {
        return false;
    }
    if (validate_all_params(params) != VALID_OK) {
        return false;
    }

    t_init = heating_get_initial_temp_c(params->condition);
    delta_t = (uint16_t)(params->target_temp_c - t_init);
    c_x100 = heating_get_specific_heat_x100(params->category);
    power_w = heating_get_power_watts(params->power_level);

    /* E * 100 = m * c_x100 * delta_T */
    energy_x100 = (uint32_t)params->weight_g * (uint32_t)c_x100 * (uint32_t)delta_t;
    /* Effective power * 100 = P_rated * EFFICIENCY_PERCENT */
    denom = (uint32_t)power_w * (uint32_t)EFFICIENCY_PERCENT;

    /* Rounded integer division */
    calc_s = (energy_x100 + (denom / 2U)) / denom;

    /* Enforce safety limits */
    if (calc_s < (uint32_t)HEATING_TIME_MIN_S) {
        calc_s = (uint32_t)HEATING_TIME_MIN_S;
    } else if (calc_s > (uint32_t)HEATING_TIME_MAX_S) {
        calc_s = (uint32_t)HEATING_TIME_MAX_S;
    }

    *out_seconds = (uint16_t)calc_s;
    return true;
}
