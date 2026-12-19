#ifndef INPUT_DRIVER_H
#define INPUT_DRIVER_H
#include "hal.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum {
    INPUT_KEY_1 = 0,
    INPUT_KEY_2,
    INPUT_KEY_3,
    INPUT_KEY_UP,
    INPUT_KEY_DOWN,
    INPUT_KEY_LEFT,
    INPUT_KEY_RIGHT,
    INPUT_KEY_PRESS,
    INPUT_KEY_COUNT
} input_key_t;

typedef struct input_config {
    uint8_t pins[INPUT_KEY_COUNT];
} input_config_t;

typedef struct input {
    hal_context_t *hal;
    uint8_t pins[INPUT_KEY_COUNT];
} input_t;

// initialize the pin driver
hal_status_t input_init(input_t *input, hal_context_t *hal, const input_config_t *config);
// Sets *pressed to 1 if the key is held, 0 if not. The active-low detail is
// handled here, so callers only ever see pressed or not pressed. 
hal_status_t input_read_key(input_t *input, input_key_t key, uint8_t *pressed);

// Reads every key at once. Bit n of *mask is set if key n is held, so simultaneous presses work
hal_status_t input_read_all(input_t *input, uint16_t *mask);
// shutdown the pin driver
void input_shutdown(input_t *input);

#ifdef __cplusplus
}  
#endif
#endif // INPUT_DRIVER_H