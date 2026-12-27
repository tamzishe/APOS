#include "lcd_glue.h"

#include <QElapsedTimer>
#include <algorithm>
#include <cstring>

static const uint16_t *row(const QImage &img, int y)
{
    return reinterpret_cast<const uint16_t *>(img.constScanLine(y));
}

LcdGlue::LcdGlue(lcd_t *lcd, QWidget *widget)
    : lcd_(lcd),
      widget_(widget),
      frame_(lcd->width, lcd->height, QImage::Format_RGB16),
      prev_(lcd->width, lcd->height, QImage::Format_RGB16),
      have_prev_(false)
{
}

hal_status_t LcdGlue::present()
{
    QElapsedTimer timer;
    timer.start();

    // Render into a reusable 16-bit image (RGB565, native byte order).
    frame_.fill(Qt::black);
    widget_->render(&frame_);
    stats_.render_ms = timer.nsecsElapsed() / 1e6;

    // Find the bounding box of every pixel that differs from last time.
    timer.restart();
    const int w = frame_.width();
    const int h = frame_.height();
    int x0 = w, x1 = -1, y0 = h, y1 = -1;

    if (!have_prev_) {
        x0 = 0; x1 = w - 1; y0 = 0; y1 = h - 1;   // first frame: everything
    } else {
        for (int y = 0; y < h; y++) {
            const uint16_t *a = row(frame_, y);
            const uint16_t *b = row(prev_, y);
            if (std::memcmp(a, b, size_t(w) * sizeof(uint16_t)) == 0) {
                continue;
            }
            int first = 0;
            while (a[first] == b[first]) first++;
            int last = w - 1;
            while (a[last] == b[last]) last--;
            x0 = std::min(x0, first);
            x1 = std::max(x1, last);
            y0 = std::min(y0, y);
            y1 = y;
        }
    }
    stats_.diff_ms = timer.nsecsElapsed() / 1e6;
    stats_.sent = false;

    if (x1 < 0) {
        return HAL_OK;   // nothing changed
    }

    // Copy the changed rectangle into one contiguous buffer, so it goes out
    // as a single stream instead of one SPI transfer per row.
    timer.restart();
    const int rw = x1 - x0 + 1;
    const int rh = y1 - y0 + 1;
    rect_.resize(size_t(rw) * size_t(rh));
    for (int y = 0; y < rh; y++) {
        std::memcpy(&rect_[size_t(y) * size_t(rw)], row(frame_, y0 + y) + x0,
                    size_t(rw) * sizeof(uint16_t));
    }

    // The driver's window end is exclusive, hence the +1. 
    hal_status_t s = lcd_set_window(lcd_, uint16_t(x0), uint16_t(y0),
                                    uint16_t(x1 + 1), uint16_t(y1 + 1));
    if (s != HAL_OK) {
        return s;
    }
    s = lcd_write_pixels(lcd_, rect_.data(), uint32_t(rect_.size()));
    if (s != HAL_OK) {
        return s;   // prev_ is untouched, so the next frame retries this region
    }
    stats_.send_ms = timer.nsecsElapsed() / 1e6;

    stats_.x = x0; stats_.y = y0; stats_.w = rw; stats_.h = rh;
    stats_.sent = true;

    // Only now does the display match frame_, so only now remember it.
    have_prev_ = true;
    frame_.swap(prev_);
    return HAL_OK;
}