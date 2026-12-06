/**
 * @file input_validation.c
 * @brief Input validation implementation for Smart Microwave parameters.
 */

#include "config.h"
#include "input_validation.h"
#include "heating_algorithm.h"

bool validate_food_category(FoodCategory_t category) {
    return ((uint8_t)category < (uint8_t)FOOD_COUNT);
}

bool validate_weight(uint16_t weight_g) {
    return (weight_g >= WEIGHT_MIN_G) && (weight_g <= WEIGHT_MAX_G);
}

bool validate_condition(FoodCondition_t condition) {
    return ((uint8_t)condition < (uint8_t)COND_COUNT);
}

bool validate_target_temperature(int16_t target_temp_c, int16_t initial_temp_c) {
    if ((target_temp_c < TEMP_TARGET_MIN_C) || (target_temp_c > TEMP_TARGET_MAX_C)) {
        return false;
    }
    if (target_temp_c <= initial_temp_c) {
        return false;
    }
    return true;
}

bool validate_power_level(PowerLevel_t power) {
    return ((uint8_t)power < (uint8_t)POWER_COUNT);
}

ValidationResult_t validate_all_params(const MicrowaveParams_t *params) {
    int16_t initial_temp;

    if (params == 0) {
        return ERR_INVALID_CATEGORY;
    }
    if (!validate_food_category(params->category)) {
        return ERR_INVALID_CATEGORY;
    }
    if (!validate_weight(params->weight_g)) {
        return ERR_INVALID_WEIGHT;
    }
    if (!validate_condition(params->condition)) {
        return ERR_INVALID_CONDITION;
    }

    initial_temp = heating_get_initial_temp_c(params->condition);
    if ((params->target_temp_c < TEMP_TARGET_MIN_C) ||
        (params->target_temp_c > TEMP_TARGET_MAX_C)) {
        return ERR_INVALID_TARGET_TEMP;
    }
    if (params->target_temp_c <= initial_temp) {
        return ERR_TEMP_NOT_GREATER;
    }
    if (!validate_power_level(params->power_level)) {
        return ERR_INVALID_POWER;
    }

    return VALID_OK;
}
