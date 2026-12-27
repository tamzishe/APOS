#ifndef LCD_GLUE_H
#define LCD_GLUE_H

#include <QImage>
#include <QWidget>
#include <cstdint>
#include <vector>

#include "lcd_driver.h"

// Timing and region of the last present(), for tuning.
struct PresentStats {
    double render_ms = 0;
    double diff_ms   = 0;
    double send_ms   = 0;
    int x = 0, y = 0, w = 0, h = 0;   // region sent
    bool sent = false;                // false if nothing changed
};

// Renders a widget into memory, finds what changed since the last frame,
// and sends only that rectangle to the LCD. The widget's size must equal
// the LCD's size.
class LcdGlue {
public:
    LcdGlue(lcd_t *lcd, QWidget *widget);

    hal_status_t present();
    const PresentStats &stats() const { return stats_; }

private:
    lcd_t *lcd_;
    QWidget *widget_;
    QImage frame_;                  // newest render
    QImage prev_;                   // what the display currently shows
    bool have_prev_;
    std::vector<uint16_t> rect_;    // changed region, packed contiguously
    PresentStats stats_;
};

#endif