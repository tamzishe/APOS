#include "input_driver.h"

#include <stddef.h>

hal_status_t input_init(input_t *input, hal_context_t *hal,
                        const input_config_t *config)
{
    if (input == NULL || hal == NULL || config == NULL) {
        return HAL_ERR_INVALID_ARG;
    }

    input->hal = hal;
    for (int k = 0; k < INPUT_KEY_COUNT; k++) {
        input->pins[k] = config->pins[k];
        hal_status_t s = hal_pin_configure(hal, input->pins[k],
                                           HAL_PIN_INPUT, HAL_PULL_UP);
        if (s != HAL_OK) {
            input->hal = NULL;
            return s;
        }
    }
    return HAL_OK;
}

void input_shutdown(input_t *input)
{
    if (input != NULL) {
        input->hal = NULL;  
    }
}

hal_status_t input_read_key(input_t *input, input_key_t key, uint8_t *pressed)
{
    if (input == NULL || input->hal == NULL || pressed == NULL ||
        (int)key < 0 || key >= INPUT_KEY_COUNT) {
        return HAL_ERR_INVALID_ARG;
    }

    uint8_t level = 1;
    hal_status_t s = hal_pin_read(input->hal, input->pins[key], &level);
    if (s != HAL_OK) {
        return s;
    }

    *pressed = (level == 0) ? 1 : 0;   /* active-low: 0 means held */
    return HAL_OK;
}

hal_status_t input_read_all(input_t *input, uint16_t *mask)
{
    if (input == NULL || mask == NULL) {
        return HAL_ERR_INVALID_ARG;
    }

    uint16_t result = 0;
    for (int k = 0; k < INPUT_KEY_COUNT; k++) {
        uint8_t pressed = 0;
        hal_status_t s = input_read_key(input, (input_key_t)k, &pressed);
        if (s != HAL_OK) {
            return s;
        }
        if (pressed) {
            result |= (uint16_t)(1u << k);
        }
    }
    *mask = result;
    return HAL_OK;
}