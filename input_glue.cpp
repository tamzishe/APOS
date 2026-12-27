#include "input_glue.h"

#include <QCoreApplication>
#include <QKeyEvent>

// Which Qt key each HAT key becomes, in input_key_t order. These are
// placeholders: match them to the keys your MainWindow already handles.
static const int KEY_MAP[INPUT_KEY_COUNT] = {
    Qt::Key_Escape,   // KEY1
    Qt::Key_Space,    // KEY2
    Qt::Key_Tab,      // KEY3
    Qt::Key_Up,
    Qt::Key_Down,
    Qt::Key_Left,
    Qt::Key_Right,
    Qt::Key_Return,   // joystick press
};

InputGlue::InputGlue(input_t *input, QWidget *target)
    : input_(input), target_(target), candidate_(0), stable_(0)
{
}

hal_status_t InputGlue::poll()
{
    uint16_t raw = 0;
    hal_status_t s = input_read_all(input_, &raw);
    if (s != HAL_OK) {
        return s;
    }

    if (raw != candidate_) {   // changed: wait for the next poll to confirm
        candidate_ = raw;
        return HAL_OK;
    }
    if (candidate_ == stable_) {
        return HAL_OK;
    }

    const uint16_t changed = uint16_t(candidate_ ^ stable_);
    for (int k = 0; k < INPUT_KEY_COUNT; k++) {
        if (!(changed & (1u << k))) {
            continue;
        }
        const bool pressed = (candidate_ & (1u << k)) != 0;
        QCoreApplication::postEvent(
            target_,
            new QKeyEvent(pressed ? QEvent::KeyPress : QEvent::KeyRelease,
                          KEY_MAP[k], Qt::NoModifier));
    }
    stable_ = candidate_;
    return HAL_OK;
}