#include <stdio.h>
#include <stdlib.h>

#include "lcd_hat.h"
#include "hal.h"
#include "lcd_driver.h"

#define RGB565_RED   0xF800
#define RGB565_GREEN 0x07E0
#define RGB565_BLUE  0x001F
#define RGB565_WHITE 0xFFFF
#define RGB565_BLACK 0x0000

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
    lcd_config_t lcd_cfg = {
        .width   = LCD_WIDTH,
        .height  = LCD_HEIGHT,
        .rst_pin = LCD_RST_PIN,
        .dc_pin  = LCD_DC_PIN,
        .bl_pin  = LCD_BL_PIN,
    };

    hal_context_t *hal = NULL;
    lcd_t lcd;

    check(hal_init(&hal_cfg, &hal), "hal_init");
    check(lcd_driver_init(&lcd, hal, &lcd_cfg), "lcd_driver_init");

    const uint16_t colors[] = { RGB565_RED, RGB565_GREEN, RGB565_BLUE,
                                RGB565_WHITE, RGB565_BLACK };
    const char *names[] = { "red", "green", "blue", "white", "black" };

    for (int i = 0; i < 5; i++) {
        check(lcd_fill_screen(&lcd, colors[i]), names[i]);
        hal_delay_ms(1500);
    }

    lcd_driver_shutdown(&lcd);
    hal_shutdown(hal);
    printf("done\n");
    return EXIT_SUCCESS;
}