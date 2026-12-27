#ifndef INPUT_GLUE_H
#define INPUT_GLUE_H

#include <QWidget>
#include <cstdint>

#include "input_driver.h"

// Polls the HAT's keys and posts Qt key events to a widget. Call poll()
// about every 10 ms. A change must read the same twice in a row before it
// counts, which filters out contact bounce. 
class InputGlue {
public:
    InputGlue(input_t *input, QWidget *target);

    hal_status_t poll();

private:
    input_t *input_;
    QWidget *target_;
    uint16_t candidate_;   // latest reading
    uint16_t stable_;      // last confirmed state
};

#endif