#include <stdio.h>
#include <stdlib.h>

#include "lcd_hat.h"
#include "hal.h"
#include "input_driver.h"

static const char *KEY_NAMES[INPUT_KEY_COUNT] = {
    "KEY1", "KEY2", "KEY3", "UP", "DOWN", "LEFT", "RIGHT", "PRESS"
};

static void check(hal_status_t s, const char *what)
{
    if (s != HAL_OK) {
        fprintf(stderr, "FAILED: %s (status code %d)\n", what, (int)s);
        exit(EXIT_FAILURE);
    }
    printf("ok: %s\n", what);
}

int main(void)
{
    hal_config_t hal_cfg = {
        .spi_device_path   = LCD_SPI_DEVICE,
        .spi_speed_hz      = LCD_SPI_SPEED_HZ,
        .spi_mode          = LCD_SPI_MODE,
        .spi_bits_per_word = 8,
    };
    input_config_t in_cfg = {
        .pins = {
            [INPUT_KEY_1]     = KEY1_PIN,
            [INPUT_KEY_2]     = KEY2_PIN,
            [INPUT_KEY_3]     = KEY3_PIN,
            [INPUT_KEY_UP]    = JS_UP_PIN,
            [INPUT_KEY_DOWN]  = JS_DOWN_PIN,
            [INPUT_KEY_LEFT]  = JS_LEFT_PIN,
            [INPUT_KEY_RIGHT] = JS_RIGHT_PIN,
            [INPUT_KEY_PRESS] = JS_PRESS_PIN,
        },
    };

    hal_context_t *hal = NULL;
    input_t input;

    check(hal_init(&hal_cfg, &hal), "hal_init");
    check(input_init(&input, hal, &in_cfg), "input_init");

    printf("Press keys for 30 seconds. Idle should print nothing.\n");

    uint16_t last = 0;
    for (int i = 0; i < 3000; i++) {          /* 3000 x 10 ms = 30 s */
        uint16_t mask = 0;
        check(input_read_all(&input, &mask), "read");  
        if (mask != last) {
            printf("held:");
            for (int k = 0; k < INPUT_KEY_COUNT; k++) {
                if (mask & (1u << k)) {
                    printf(" %s", KEY_NAMES[k]);
                }
            }
            printf("%s\n", mask ? "" : " (none)");
            last = mask;
        }
        hal_delay_ms(10);
    }

    input_shutdown(&input);
    hal_shutdown(hal);
    printf("done\n");
    return EXIT_SUCCESS;
}