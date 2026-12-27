#ifndef LCD_DRIVER_H
#define LCD_DRIVER_H
#include "hal.h"
#include <stdint.h>

#define LCD_DRIVER_WIDTH 240
#define LCD_DRIVER_HEIGHT 240
#define LCD_DRIVER_RST_PIN 27
#define LCD_DRIVER_DC_PIN 25
#define LCD_DRIVER_BL_PIN 24

#ifdef __cplusplus
extern "C"
{
#endif
    typedef struct lcd_config {
        uint16_t width;
        uint16_t height;
        uint8_t  rst_pin;   
        uint8_t  dc_pin;
        uint8_t  bl_pin;
        uint8_t  madctl; // screen orientation (0x60 for 90 degrees clockwise)
    } lcd_config_t;    
    // LCD driver struct
    typedef struct lcd {
        hal_context_t *hal;   /* borrowed: the caller owns it */
        uint16_t width;
        uint16_t height;
        uint8_t  rst_pin;
        uint8_t  dc_pin;
        uint8_t  bl_pin;
    } lcd_t;

    // initialize the LCD driver
    hal_status_t  lcd_driver_init(lcd_t *lcd, hal_context_t *hal, const lcd_config_t *config);
    // set window for LCD
    hal_status_t  lcd_set_window(lcd_t *lcd, uint16_t x_start, uint16_t y_start, uint16_t x_end, uint16_t y_end);
    // send data to LCD
    hal_status_t lcd_write_pixels(lcd_t *lcd, const uint16_t *pixels, uint32_t count);

    // backlight control
    hal_status_t  lcd_set_backlight(lcd_t *lcd, uint8_t value);
    // fill the screen with a color
    hal_status_t  lcd_fill_screen(lcd_t *lcd, uint16_t color);
    // shutdown the LCD driver
    void  lcd_driver_shutdown(lcd_t *lcd);

#ifdef __cplusplus
}
#endif
#endif // LCD_DRIVER_H