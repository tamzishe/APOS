#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "hal.h"

#define DC_PIN        25      /* GPIO number. From memory of the HAT pinout; verify on Waveshare's page. */
#define BIG_TRANSFER  10000   /* bigger than the 4096-byte chunk size, to test the splitting */

static void check(hal_status_t status, const char *what, hal_context_t *ctx)
{
    if (status != HAL_OK) {
        fprintf(stderr, "FAILED: %s (status code %d)\n", what, (int)status);
        hal_shutdown(ctx);
        exit(EXIT_FAILURE);
    }
    printf("ok: %s\n", what);
}

static double elapsed_ms(const struct timespec *a, const struct timespec *b)
{
    return (b->tv_sec - a->tv_sec) * 1000.0 + (b->tv_nsec - a->tv_nsec) / 1e6;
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

    /* DC low means "the bytes I send next are commands". */
    check(hal_pin_configure(ctx, DC_PIN, HAL_PIN_OUTPUT, HAL_PULL_NONE),
          "configure DC pin", ctx);
    check(hal_pin_write(ctx, DC_PIN, 0), "DC low (command mode)", ctx);

    /* Test 1: a single byte. 0x00 is the ST7789's NOP command, so it does nothing. */
    uint8_t nop = 0x00;
    check(hal_spi_write_buffer(ctx, &nop, 1), "write 1 byte", ctx);

    /* Test 2: a large buffer of NOPs, to exercise the chunk splitting. */
    uint8_t *big = calloc(BIG_TRANSFER, 1);
    if (big == NULL) {
        fprintf(stderr, "FAILED: out of memory\n");
        hal_shutdown(ctx);
        return EXIT_FAILURE;
    }

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    hal_status_t st = hal_spi_write_buffer(ctx, big, BIG_TRANSFER);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    free(big);
    check(st, "write 10000 bytes (multiple chunks)", ctx);

    double ms = elapsed_ms(&t0, &t1);
    printf("10000 bytes took %.2f ms (about %.0f kB/s)\n", ms, BIG_TRANSFER / ms);

    hal_shutdown(ctx);
    printf("done\n");
    return EXIT_SUCCESS;
}