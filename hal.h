#ifndef HAL_H
#define HAL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum
    {
        HAL_OK = 0,
        HAL_ERR_INVALID_ARG,
        HAL_ERR_OPEN,
        HAL_ERR_CONFIG,
        HAL_ERR_TRANSFER,
        HAL_ERR_GPIO
    } hal_status_t;

    typedef enum
    {
        HAL_PIN_INPUT = 0,
        HAL_PIN_OUTPUT
    } hal_pin_direction_t;

    typedef enum
    {
        HAL_PULL_NONE = 0,
        HAL_PULL_UP,
        HAL_PULL_DOWN
    } hal_pin_pull_t;

    //Settings passed to hal_init
    typedef struct hal_config
    {
        const char *spi_device_path;
        uint32_t spi_speed_hz;
        uint8_t spi_mode; // SPI mode 0-3
        uint8_t spi_bits_per_word;
    } hal_config_t;

    typedef struct hal_context hal_context_t;

    // Opens the SPI device and prepares GPIO access. On success, *context points to a new context
    // Returns HAL_ERR_INVALID_ARG for null pointers, HAL_ERR_OPEN if the device can't be opened, HAL_ERR_CONFIG if it rejects the settings
    hal_status_t hal_init(const hal_config_t *config, hal_context_t **context);

    // Releases everything hal_init acquired. Safe to call with NULL
    void hal_shutdown(hal_context_t *context);

    // Sends length bytes over SPI. Large buffers are split internally
    hal_status_t hal_spi_write_buffer(hal_context_t *context, const uint8_t *data, uint32_t length);

    // Reads length bytes over SPI. Not needed for the display; implement later
    hal_status_t hal_spi_read_buffer(hal_context_t *context, uint8_t *data, uint32_t length);

    // Claims a GPIO pin. pin is the GPIO number, not the physical header position
    // pull is for inputs
    hal_status_t hal_pin_configure(hal_context_t *context, uint8_t pin, hal_pin_direction_t direction, hal_pin_pull_t pull);

    // Sets an output pin. value 0 is low, any nonzero value is high
    hal_status_t hal_pin_write(hal_context_t *context, uint8_t pin, uint8_t value);

    // Reads an input pin into *value (0 low, 1 high)
    hal_status_t hal_pin_read(hal_context_t *context, uint8_t pin, uint8_t *value);

    void hal_delay_ms(uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif /* HAL_H */