/**
 * @file input_validation.h
 * @brief Parameter definitions and input validation for Smart Microwave.
 */

#ifndef INPUT_VALIDATION_H
#define INPUT_VALIDATION_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    FOOD_VEGETABLES = 0,
    FOOD_RICE       = 1,
    FOOD_MEAT       = 2,
    FOOD_MILK       = 3,
    FOOD_OTHER      = 4,
    FOOD_COUNT      = 5
} FoodCategory_t;

typedef enum {
    COND_FROZEN       = 0,
    COND_REFRIGERATED = 1,
    COND_ROOM_TEMP    = 2,
    COND_COUNT        = 3
} FoodCondition_t;

typedef enum {
    POWER_LOW    = 0,
    POWER_MEDIUM = 1,
    POWER_HIGH   = 2,
    POWER_COUNT  = 3
} PowerLevel_t;

typedef struct {
    FoodCategory_t  category;
    uint16_t        weight_g;
    FoodCondition_t condition;
    int16_t         target_temp_c;
    PowerLevel_t    power_level;
    bool            is_valid;
} MicrowaveParams_t;

typedef enum {
    VALID_OK = 0,
    ERR_INVALID_CATEGORY,
    ERR_INVALID_WEIGHT,
    ERR_INVALID_CONDITION,
    ERR_INVALID_TARGET_TEMP,
    ERR_TEMP_NOT_GREATER,
    ERR_INVALID_POWER
} ValidationResult_t;

/**
 * @brief Validate food category enum value.
 */
bool validate_food_category(FoodCategory_t category);

/**
 * @brief Validate food weight (50 g to 2000 g).
 */
bool validate_weight(uint16_t weight_g);

/**
 * @brief Validate initial food condition enum value.
 */
bool validate_condition(FoodCondition_t condition);

/**
 * @brief Validate target temperature (30 C to 100 C, and > initial temp).
 */
bool validate_target_temperature(int16_t target_temp_c, int16_t initial_temp_c);

/**
 * @brief Validate microwave power level enum value.
 */
bool validate_power_level(PowerLevel_t power);

/**
 * @brief Validate all microwave parameters together.
 * @return VALID_OK if all parameters are valid, or specific error code.
 */
ValidationResult_t validate_all_params(const MicrowaveParams_t *params);

#endif /* INPUT_VALIDATION_H */
