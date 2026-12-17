#include "hal.h"

#include <errno.h>
#include <fcntl.h>
#include <gpiod.h>
#include <linux/spi/spidev.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#include <string.h>

#define HAL_GPIO_CHIP_PATH "/dev/gpiochip0"
#define HAL_MAX_PINS       40
#define HAL_SPI_CHUNK      4096
#define HAL_CONSUMER_NAME  "apos-hal"

/// this provides the commands all the context they need to complete actions
struct hal_context {
    int spi_fd; // file descriptor
    struct gpiod_chip *chip;
    struct gpiod_line_request *lines[HAL_MAX_PINS];
    hal_pin_direction_t directions[HAL_MAX_PINS];
};

// initialize the HAL 
hal_status_t hal_init(const hal_config_t *config, hal_context_t **ctx)
{
    // arguments missing?
    if (config == NULL || ctx == NULL || config->spi_device_path == NULL ||
        config->spi_mode > 3) {
        return HAL_ERR_INVALID_ARG;
    }

    // create the context
    hal_context_t *c = calloc(1, sizeof(*c));
    if (c == NULL) {
        return HAL_ERR_OPEN;
    }

    c->spi_fd = -1;

    // select the device path
    c->spi_fd = open(config->spi_device_path, O_RDWR);
    if (c->spi_fd < 0) {
        hal_shutdown(c);
        return HAL_ERR_OPEN;
    }

    uint8_t  mode  = config->spi_mode;
    uint8_t  bits  = config->spi_bits_per_word;
    uint32_t speed = config->spi_speed_hz;

    if (ioctl(c->spi_fd, SPI_IOC_WR_MODE, &mode) < 0 ||
        ioctl(c->spi_fd, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0 ||
        ioctl(c->spi_fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed) < 0) {
        hal_shutdown(c);
        return HAL_ERR_CONFIG;
    }

    c->chip = gpiod_chip_open(HAL_GPIO_CHIP_PATH);
    if (c->chip == NULL) {
        hal_shutdown(c);
        return HAL_ERR_GPIO;
    }

    *ctx = c;
    return HAL_OK;
}

// release pins and close the context 
void hal_shutdown(hal_context_t *ctx)
{
    if (ctx == NULL) {
        return;
    }
    for (int i = 0; i < HAL_MAX_PINS; i++) {
        if (ctx->lines[i] != NULL) {
            gpiod_line_request_release(ctx->lines[i]);
        }
    }
    if (ctx->chip != NULL) {
        gpiod_chip_close(ctx->chip);
    }
    if (ctx->spi_fd >= 0) {
        close(ctx->spi_fd);
    }
    free(ctx);
}

// performs the transfer for SPI
static hal_status_t spi_transfer(hal_context_t *ctx, const uint8_t *tx, uint8_t *rx, uint32_t length)
{
    uint32_t done = 0;
    while (done < length) {
        uint32_t n = length - done;
        if (n > HAL_SPI_CHUNK) {
            n = HAL_SPI_CHUNK;
        }

        struct spi_ioc_transfer xfer;
        memset(&xfer, 0, sizeof(xfer));
        xfer.tx_buf = (uintptr_t)(tx ? tx + done : NULL);
        xfer.rx_buf = (uintptr_t)(rx ? rx + done : NULL);
        xfer.len = n;

        int ret = ioctl(ctx->spi_fd, SPI_IOC_MESSAGE(1), &xfer);
        if (ret < 0 || (uint32_t)ret != n) {
            return HAL_ERR_TRANSFER;
        }
        done += n;
    }
    return HAL_OK;
}

hal_status_t hal_spi_write_buffer(hal_context_t *ctx, const uint8_t *data, uint32_t length)
{
    if (ctx == NULL || data == NULL) {
        return HAL_ERR_INVALID_ARG;
    }
    return spi_transfer(ctx, data, NULL, length);
}

hal_status_t hal_spi_read_buffer(hal_context_t *ctx, uint8_t *data, uint32_t length)
{
    if (ctx == NULL || data == NULL) {
        return HAL_ERR_INVALID_ARG;
    }
    return spi_transfer(ctx, NULL, data, length);
}

hal_status_t hal_pin_configure(hal_context_t *ctx, uint8_t pin, hal_pin_direction_t direction, hal_pin_pull_t pull)
{
    if (ctx == NULL || pin >= HAL_MAX_PINS) {
        return HAL_ERR_INVALID_ARG;
    }

    if (ctx->lines[pin] != NULL) {
        gpiod_line_request_release(ctx->lines[pin]);
        ctx->lines[pin] = NULL;
    }

    struct gpiod_line_settings *settings = gpiod_line_settings_new();
    struct gpiod_line_config *line_cfg = gpiod_line_config_new();
    struct gpiod_request_config *req_cfg = gpiod_request_config_new();
    struct gpiod_line_request *request = NULL;

    if (settings != NULL && line_cfg != NULL && req_cfg != NULL) {
        unsigned int offset = pin;

        if (direction == HAL_PIN_OUTPUT) {
            gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
            gpiod_line_settings_set_output_value(settings,
                                                 GPIOD_LINE_VALUE_INACTIVE);
        } else {
            gpiod_line_settings_set_direction(settings,
                                              GPIOD_LINE_DIRECTION_INPUT);
            if (pull == HAL_PULL_UP) {
                gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_UP);
            } else if (pull == HAL_PULL_DOWN) {
                gpiod_line_settings_set_bias(settings,
                                             GPIOD_LINE_BIAS_PULL_DOWN);
            } else {
                gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_DISABLED);
            }
        }

        gpiod_request_config_set_consumer(req_cfg, HAL_CONSUMER_NAME);

        if (gpiod_line_config_add_line_settings(line_cfg, &offset, 1,
                                                settings) == 0) {
            request = gpiod_chip_request_lines(ctx->chip, req_cfg, line_cfg);
        }
    }

    gpiod_line_settings_free(settings);
    gpiod_line_config_free(line_cfg);
    gpiod_request_config_free(req_cfg);

    if (request == NULL) {
        return HAL_ERR_GPIO;
    }

    ctx->lines[pin] = request;
    ctx->directions[pin] = direction;
    return HAL_OK;
}

hal_status_t hal_pin_write(hal_context_t *ctx, uint8_t pin, uint8_t value)
{
    if (ctx == NULL || pin >= HAL_MAX_PINS) {
        return HAL_ERR_INVALID_ARG;
    }
    if (ctx->lines[pin] == NULL || ctx->directions[pin] != HAL_PIN_OUTPUT) {
        return HAL_ERR_GPIO;
    }

    enum gpiod_line_value level =
        value ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE;

    if (gpiod_line_request_set_value(ctx->lines[pin], pin, level) < 0) {
        return HAL_ERR_GPIO;
    }
    return HAL_OK;
}

hal_status_t hal_pin_read(hal_context_t *ctx, uint8_t pin, uint8_t *value)
{
    if (ctx == NULL || value == NULL || pin >= HAL_MAX_PINS) {
        return HAL_ERR_INVALID_ARG;
    }
    if (ctx->lines[pin] == NULL) {
        return HAL_ERR_GPIO;
    }

    enum gpiod_line_value level =
        gpiod_line_request_get_value(ctx->lines[pin], pin);
    if (level == GPIOD_LINE_VALUE_ERROR) {
        return HAL_ERR_GPIO;
    }

    *value = (level == GPIOD_LINE_VALUE_ACTIVE) ? 1 : 0;
    return HAL_OK;
}

void hal_delay_ms(uint32_t ms)
{
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    while (nanosleep(&ts, &ts) == -1 && errno == EINTR) {
        // sleeping the remaining time
    }
}