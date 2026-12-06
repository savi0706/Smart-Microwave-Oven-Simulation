/**
 * @file heating_algorithm.h
 * @brief Energy-based heating-time estimation algorithm.
 *
 * NOTE: This is an educational estimation model based on E = m * c * delta_T
 *       and effective microwave power (P_rated * efficiency). It is NOT a
 *       calibrated food-safety or commercial cooking-time prediction system.
 */

#ifndef HEATING_ALGORITHM_H
#define HEATING_ALGORITHM_H

#include <stdint.h>
#include <stdbool.h>
#include "input_validation.h"

/**
 * @brief Get the approximate initial temperature (in C) for a food condition.
 */
int16_t heating_get_initial_temp_c(FoodCondition_t condition);

/**
 * @brief Get the approximate specific heat capacity scaled by 100 (0.01 J/(g*C)).
 */
uint16_t heating_get_specific_heat_x100(FoodCategory_t category);

/**
 * @brief Get the rated microwave power in Watts for a power level.
 */
uint16_t heating_get_power_watts(PowerLevel_t power);

/**
 * @brief Get human-readable short name (<=10 chars) for food category.
 */
const char *heating_get_food_name(FoodCategory_t category);

/**
 * @brief Get human-readable short name for initial condition.
 */
const char *heating_get_condition_name(FoodCondition_t condition);

/**
 * @brief Get human-readable short name for power level.
 */
const char *heating_get_power_name(PowerLevel_t power);

/**
 * @brief Calculate estimated heating time in seconds using integer arithmetic.
 *        Clamps result to [HEATING_TIME_MIN_S, HEATING_TIME_MAX_S].
 *
 * @param params Pointer to validated MicrowaveParams_t structure.
 * @param out_seconds Pointer to store calculated heating time in seconds.
 * @return true if parameters were valid and calculation succeeded, false otherwise.
 */
bool heating_calculate_time_s(const MicrowaveParams_t *params, uint16_t *out_seconds);

#endif /* HEATING_ALGORITHM_H */
