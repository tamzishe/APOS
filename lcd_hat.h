#ifndef LCD_HAT_H
#define LCD_HAT_H

// panel
#define LCD_WIDTH        240
#define LCD_HEIGHT       240
#define LCD_MADCTL       0x60 // this is to rotate the screen 90 degrees clockwise
// SPI
#define LCD_SPI_DEVICE   "/dev/spidev0.0"
#define LCD_SPI_MODE     0
#define LCD_SPI_SPEED_HZ 10000000

// Display pins (GPIO numbers)
#define LCD_RST_PIN      27
#define LCD_DC_PIN       25
#define LCD_BL_PIN       24

// Button pins (GPIO numbers)
#define KEY1_PIN         21
#define KEY2_PIN         20
#define KEY3_PIN         16
#define JS_UP_PIN        6
#define JS_DOWN_PIN      19
#define JS_LEFT_PIN      5
#define JS_RIGHT_PIN     26
#define JS_PRESS_PIN     13

#endif /* LCD_HAT_H */