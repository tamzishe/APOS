#include "lcd_driver.h"

#include <stddef.h>

#define LCD_PIXEL_CHUNK 2048   /* pixels per SPI burst: 4096 bytes, matching the HAL's chunk size */

/* ST7789 commands used by the driver */
#define CMD_SLPOUT 0x11
#define CMD_CASET  0x2A
#define CMD_RASET  0x2B
#define CMD_RAMWR  0x2C
#define CMD_MADCTL 0x36

/* One step of the init sequence: a command, its parameter bytes, and how
 * long to wait afterwards. Values are Waveshare's for this panel. */
typedef struct {
    uint8_t  cmd;
    uint8_t  nparams;
    uint8_t  params[14];
    uint16_t delay_ms;
} init_step_t;

static const init_step_t INIT_TABLE[] = {
    { CMD_SLPOUT, 0, {0},                                        120 },
    // { 0x36, 1, { 0x00 },                                           0 },  /* memory access: normal portrait */
    { 0x3A, 1, { 0x05 },                                           0 },  /* 16-bit color (RGB565) */
    { 0xB2, 5, { 0x0C, 0x0C, 0x00, 0x33, 0x33 },                   0 },
    { 0xB7, 1, { 0x00 },                                           0 },
    { 0xBB, 1, { 0x3F },                                           0 },
    { 0xC0, 1, { 0x2C },                                           0 },
    { 0xC2, 1, { 0x01 },                                           0 },
    { 0xC3, 1, { 0x0D },                                           0 },
    { 0xC6, 1, { 0x0F },                                           0 },
    { 0xD0, 2, { 0xA4, 0xA1 },                                     0 },
    { 0xD6, 1, { 0xA1 },                                           0 },
    { 0xE0, 14, { 0xF0, 0x00, 0x02, 0x01, 0x00, 0x00, 0x27,
                  0x43, 0x3F, 0x33, 0x0E, 0x0E, 0x26, 0x2E },      0 },  /* positive gamma */
    { 0xE1, 14, { 0xF0, 0x07, 0x0D, 0x0D, 0x0B, 0x16, 0x26,
                  0x43, 0x3E, 0x3F, 0x19, 0x19, 0x31, 0x3A },      0 },  /* negative gamma */
    { 0x21, 0, {0},                                                0 },  /* inversion on (this panel needs it) */
    { 0x29, 0, {0},                                               20 },  /* display on */
};

#define INIT_STEPS (sizeof(INIT_TABLE) / sizeof(INIT_TABLE[0]))

#define TRY(expr)                              \
    do {                                       \
        hal_status_t s_ = (expr);              \
        if (s_ != HAL_OK) {                    \
            return s_;                         \
        }                                      \
    } while (0)

/* DC low: the next bytes are a command. */
static hal_status_t write_command(lcd_t *lcd, uint8_t cmd)
{
    TRY(hal_pin_write(lcd->hal, lcd->dc_pin, 0));
    return hal_spi_write_buffer(lcd->hal, &cmd, 1);
}

/* DC high: the next bytes are data. */
static hal_status_t write_data(lcd_t *lcd, const uint8_t *data, uint32_t len)
{
    TRY(hal_pin_write(lcd->hal, lcd->dc_pin, 1));
    return hal_spi_write_buffer(lcd->hal, data, len);
}

static hal_status_t hardware_reset(lcd_t *lcd)
{
    TRY(hal_pin_write(lcd->hal, lcd->rst_pin, 1));
    hal_delay_ms(100);
    TRY(hal_pin_write(lcd->hal, lcd->rst_pin, 0));
    hal_delay_ms(100);
    TRY(hal_pin_write(lcd->hal, lcd->rst_pin, 1));
    hal_delay_ms(120);   /* the controller needs time to come out of reset */
    return HAL_OK;
}

hal_status_t lcd_driver_init(lcd_t *lcd, hal_context_t *hal, const lcd_config_t *config)
{
    if (lcd == NULL || hal == NULL || config == NULL ||
        config->width == 0 || config->height == 0) {
        return HAL_ERR_INVALID_ARG;
    }

    lcd->hal     = hal;
    lcd->width   = config->width;
    lcd->height  = config->height;
    lcd->rst_pin = config->rst_pin;
    lcd->dc_pin  = config->dc_pin;
    lcd->bl_pin  = config->bl_pin;

    TRY(hal_pin_configure(hal, lcd->rst_pin, HAL_PIN_OUTPUT, HAL_PULL_NONE));
    TRY(hal_pin_configure(hal, lcd->dc_pin,  HAL_PIN_OUTPUT, HAL_PULL_NONE));
    TRY(hal_pin_configure(hal, lcd->bl_pin,  HAL_PIN_OUTPUT, HAL_PULL_NONE));

    TRY(hardware_reset(lcd));

    for (size_t i = 0; i < INIT_STEPS; i++) {
        const init_step_t *step = &INIT_TABLE[i];
        TRY(write_command(lcd, step->cmd));
        if (step->nparams > 0) {
            TRY(write_data(lcd, step->params, step->nparams));
        }
        if (step->delay_ms > 0) {
            hal_delay_ms(step->delay_ms);
        }
    }
    uint8_t madctl = config->madctl;
    TRY(write_command(lcd, CMD_MADCTL));
    TRY(write_data(lcd, &madctl, 1));

    /* Backlight last, so the screen doesn't flash random memory contents. */
    return hal_pin_write(lcd->hal, lcd->bl_pin, 1);
}

void lcd_driver_shutdown(lcd_t *lcd)
{
    if (lcd == NULL || lcd->hal == NULL) {
        return;
    }
    (void)hal_pin_write(lcd->hal, lcd->bl_pin, 0);
    lcd->hal = NULL;   /* stop using the context; the caller closes the HAL */
}

hal_status_t lcd_set_window(lcd_t *lcd, uint16_t x_start, uint16_t y_start,
                            uint16_t x_end, uint16_t y_end)
{
    if (lcd == NULL || lcd->hal == NULL ||
        x_start >= x_end || y_start >= y_end ||
        x_end > lcd->width || y_end > lcd->height) {
        return HAL_ERR_INVALID_ARG;
    }

    /* The display wants inclusive end coordinates, so subtract one. */
    uint16_t x_last = (uint16_t)(x_end - 1);
    uint16_t y_last = (uint16_t)(y_end - 1);

    uint8_t cols[4] = { (uint8_t)(x_start >> 8), (uint8_t)(x_start & 0xFF),
                        (uint8_t)(x_last  >> 8), (uint8_t)(x_last  & 0xFF) };
    uint8_t rows[4] = { (uint8_t)(y_start >> 8), (uint8_t)(y_start & 0xFF),
                        (uint8_t)(y_last  >> 8), (uint8_t)(y_last  & 0xFF) };

    TRY(write_command(lcd, CMD_CASET));
    TRY(write_data(lcd, cols, sizeof(cols)));
    TRY(write_command(lcd, CMD_RASET));
    TRY(write_data(lcd, rows, sizeof(rows)));
    return write_command(lcd, CMD_RAMWR);   /* pixel data follows */
}

hal_status_t lcd_write_pixels(lcd_t *lcd, const uint16_t *pixels, uint32_t count)
{
    if (lcd == NULL || lcd->hal == NULL || pixels == NULL) {
        return HAL_ERR_INVALID_ARG;
    }

    uint8_t buf[LCD_PIXEL_CHUNK * 2];

    TRY(hal_pin_write(lcd->hal, lcd->dc_pin, 1));   /* data mode, once for the whole stream */

    uint32_t done = 0;
    while (done < count) {
        uint32_t n = count - done;
        if (n > LCD_PIXEL_CHUNK) {
            n = LCD_PIXEL_CHUNK;
        }

        /* The display wants the high byte first. Splitting with shifts gives
         * the right order whatever the machine's byte order is. */
        for (uint32_t i = 0; i < n; i++) {
            uint16_t p = pixels[done + i];
            buf[2 * i]     = (uint8_t)(p >> 8);
            buf[2 * i + 1] = (uint8_t)(p & 0xFF);
        }

        TRY(hal_spi_write_buffer(lcd->hal, buf, n * 2));
        done += n;
    }
    return HAL_OK;
}

hal_status_t lcd_fill_screen(lcd_t *lcd, uint16_t color)
{
    if (lcd == NULL || lcd->hal == NULL) {
        return HAL_ERR_INVALID_ARG;
    }

    TRY(lcd_set_window(lcd, 0, 0, lcd->width, lcd->height));

    /* One chunk of the color, sent repeatedly: no full-frame buffer needed. */
    uint16_t line[LCD_PIXEL_CHUNK];
    for (uint32_t i = 0; i < LCD_PIXEL_CHUNK; i++) {
        line[i] = color;
    }

    uint32_t remaining = (uint32_t)lcd->width * lcd->height;
    while (remaining > 0) {
        uint32_t n = (remaining > LCD_PIXEL_CHUNK) ? LCD_PIXEL_CHUNK : remaining;
        TRY(lcd_write_pixels(lcd, line, n));
        remaining -= n;
    }
    return HAL_OK;
}

hal_status_t lcd_set_backlight(lcd_t *lcd, uint8_t on)
{
    if (lcd == NULL || lcd->hal == NULL) {
        return HAL_ERR_INVALID_ARG;
    }
    return hal_pin_write(lcd->hal, lcd->bl_pin, on ? 1 : 0);
}