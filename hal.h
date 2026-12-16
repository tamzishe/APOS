#ifndef HAL_H
#define HAL_H
#include <stdint.h>

typedef enum {
    HAL_OK = 0,
    HAL_ERR_INVALID_ARG,
    HAL_ERR_OPEN,
    HAL_ERR_CONFIG,
    HAL_ERR_TRANSFER,
    HAL_ERR_GPIO
} hal_status_t;

// the context
typedef struct hal_context hal_context_t;

// the HAL interface functions
hal_status_t hal_spi_init(void);
void hal_spi_shutdown(void);
hal_status_t hal_spi_write_buffer(const uint8_t *data, uint32_t length);
hal_status_t hal_spi_read_buffer(uint8_t *data, uint32_t length);
hal_status_t hal_pin_write(uint8_t pin, uint8_t value);
hal_status_t hal_pin_read(uint8_t pin, uint8_t *value); // pin refers to the GPIO number
hal_status_t hal_pin_configure(uint8_t pin, uint8_t direction, uint8_t pull);
hal_status_t hal_delay_ms(uint32_t ms);

#endif // HAL_H