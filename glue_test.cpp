#include <QApplication>
#include <QKeyEvent>
#include <QPainter>
#include <QTimer>
#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "lcd_hat.h"
#include "hal.h"
#include "input_driver.h"
#include "input_glue.h"
#include "lcd_driver.h"
#include "lcd_glue.h"

class TestWidget : public QWidget {
public:
    TestWidget() { setFixedSize(BOARD_LCD_WIDTH, BOARD_LCD_HEIGHT); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.fillRect(rect(), QColor(20, 32, 64));
        p.fillRect(x_, y_, 40, 40, color_);
        p.setPen(Qt::white);
        p.drawText(rect().adjusted(0, 4, 0, 0),
                   Qt::AlignHCenter | Qt::AlignTop, "APOS glue test");
    }

    void keyPressEvent(QKeyEvent *e) override
    {
        const int step = 8;
        switch (e->key()) {
        case Qt::Key_Left:   x_ = std::max(0, x_ - step); break;
        case Qt::Key_Right:  x_ = std::min(width() - 40, x_ + step); break;
        case Qt::Key_Up:     y_ = std::max(0, y_ - step); break;
        case Qt::Key_Down:   y_ = std::min(height() - 40, y_ + step); break;
        case Qt::Key_Return: color_ = (color_ == Qt::green) ? QColor(Qt::red)
                                                            : QColor(Qt::green); break;
        case Qt::Key_Escape: QCoreApplication::quit(); return;
        default: return;
        }
        printf("key -> square at (%d, %d)\n", x_, y_);
        update();
    }

private:
    int x_ = 100, y_ = 100;
    QColor color_ = Qt::green;
};

static void die(hal_status_t s, const char *what)
{
    fprintf(stderr, "FAILED: %s (status code %d)\n", what, (int)s);
    exit(EXIT_FAILURE);
}

int main(int argc, char **argv)
{
    // No display server on a Lite install: render into memory.
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }
    QApplication app(argc, argv);

    hal_config_t hal_cfg = {
        .spi_device_path   = BOARD_LCD_SPI_DEVICE,
        .spi_speed_hz      = BOARD_LCD_SPI_SPEED_HZ,
        .spi_mode          = BOARD_LCD_SPI_MODE,
        .spi_bits_per_word = 8,
    };
    lcd_config_t lcd_cfg = {
        .width   = BOARD_LCD_WIDTH,
        .height  = BOARD_LCD_HEIGHT,
        .rst_pin = BOARD_LCD_RST_PIN,
        .dc_pin  = BOARD_LCD_DC_PIN,
        .bl_pin  = BOARD_LCD_BL_PIN,
    };
    input_config_t in_cfg = {};
    in_cfg.pins[INPUT_KEY_1]     = BOARD_KEY1_PIN;
    in_cfg.pins[INPUT_KEY_2]     = BOARD_KEY2_PIN;
    in_cfg.pins[INPUT_KEY_3]     = BOARD_KEY3_PIN;
    in_cfg.pins[INPUT_KEY_UP]    = BOARD_JS_UP_PIN;
    in_cfg.pins[INPUT_KEY_DOWN]  = BOARD_JS_DOWN_PIN;
    in_cfg.pins[INPUT_KEY_LEFT]  = BOARD_JS_LEFT_PIN;
    in_cfg.pins[INPUT_KEY_RIGHT] = BOARD_JS_RIGHT_PIN;
    in_cfg.pins[INPUT_KEY_PRESS] = BOARD_JS_PRESS_PIN;

    hal_context_t *hal = nullptr;
    lcd_t lcd;
    input_t input;

    hal_status_t s = hal_init(&hal_cfg, &hal);
    if (s != HAL_OK) die(s, "hal_init");
    s = lcd_init(&lcd, hal, &lcd_cfg);
    if (s != HAL_OK) die(s, "lcd_init");
    s = input_init(&input, hal, &in_cfg);
    if (s != HAL_OK) die(s, "input_init");

    TestWidget widget;
    widget.show();

    LcdGlue lcd_glue(&lcd, &widget);
    InputGlue input_glue(&input, &widget);

    QTimer input_timer;
    QObject::connect(&input_timer, &QTimer::timeout, [&]() {
        hal_status_t st = input_glue.poll();
        if (st != HAL_OK) {
            fprintf(stderr, "input poll failed (%d)\n", (int)st);
            QCoreApplication::quit();
        }
    });
    input_timer.start(10);

    QTimer frame_timer;
    QObject::connect(&frame_timer, &QTimer::timeout, [&]() {
        hal_status_t st = lcd_glue.present();
        if (st != HAL_OK) {
            fprintf(stderr, "present failed (%d)\n", (int)st);
            QCoreApplication::quit();
            return;
        }
        const PresentStats &p = lcd_glue.stats();
        if (p.sent) {
            printf("sent %dx%d at (%d,%d): render %.1f ms, diff %.1f ms, send %.1f ms\n",
                   p.w, p.h, p.x, p.y, p.render_ms, p.diff_ms, p.send_ms);
        }
    });
    frame_timer.start(33);

    int rc = app.exec();

    lcd_shutdown(&lcd);
    input_shutdown(&input);
    hal_shutdown(hal);
    return rc;
}