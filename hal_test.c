#include <stdio.h>
#include <stdlib.h>

#include "hal.h"

#define BACKLIGHT_PIN 24

static void check(hal_status_t status, const char *what, hal_context_t *ctx)
{
    if (status != HAL_OK) {
        fprintf(stderr, "FAILED: %s (status code %d)\n", what, (int)status);
        hal_shutdown(ctx);
        exit(EXIT_FAILURE);
    }
    printf("ok: %s\n", what);
}

int main(void)
{
    hal_config_t config = {
        .spi_device_path   = "/dev/spidev0.0",
        .spi_speed_hz      = 10000000,
        .spi_mode          = 0,
        .spi_bits_per_word = 8,
    };

    hal_context_t *ctx = NULL;

    check(hal_init(&config, &ctx), "hal_init", NULL);
    check(hal_pin_configure(ctx, BACKLIGHT_PIN, HAL_PIN_OUTPUT, HAL_PULL_NONE),
          "configure backlight pin", ctx);

    // Off, on, off, on, two seconds each, so the change is easy to see
    for (int i = 0; i < 2; i++) {
        check(hal_pin_write(ctx, BACKLIGHT_PIN, 0), "backlight off", ctx);
        hal_delay_ms(2000);
        check(hal_pin_write(ctx, BACKLIGHT_PIN, 1), "backlight on", ctx);
        hal_delay_ms(2000);
    }

    hal_shutdown(ctx);
    printf("done\n");
    return EXIT_SUCCESS;
}