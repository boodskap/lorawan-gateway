/*
 * The card's temperature sensor (STTS751) over ESP-IDF's I2C driver. The HAL
 * corrects the signal strength with it. If the card has none, opening still
 * succeeds and every transfer fails: the HAL then uses a fixed temperature.
 */
#include "driver/i2c_master.h"
#include "lgw_port_esp.h"
#include "loragw_i2c.h"

#define I2C_FD 1000
#define I2C_TIMEOUT_MS 20

static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_dev;
static uint8_t s_addr;

esp_err_t lgw_port_i2c_init(int sda_gpio, int scl_gpio)
{
    const i2c_master_bus_config_t cfg = {
        .i2c_port = -1,
        .sda_io_num = sda_gpio,
        .scl_io_num = scl_gpio,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    return i2c_new_master_bus(&cfg, &s_bus);
}

int i2c_linuxdev_open(const char *path, uint8_t device_addr, int *i2c_fd)
{
    (void)path;
    if (i2c_fd == NULL) {
        return LGW_I2C_ERROR;
    }
    if (s_dev != NULL) {
        (void)i2c_master_bus_rm_device(s_dev);
        s_dev = NULL;
    }
    const i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = device_addr,
        .scl_speed_hz = 100000,
    };
    if (s_bus != NULL && i2c_master_bus_add_device(s_bus, &cfg, &s_dev) != ESP_OK) {
        s_dev = NULL;
    }
    s_addr = device_addr;
    *i2c_fd = I2C_FD;
    return LGW_I2C_SUCCESS;
}

int i2c_linuxdev_close(int i2c_fd)
{
    if (i2c_fd != I2C_FD) {
        return LGW_I2C_ERROR;
    }
    if (s_dev != NULL) {
        (void)i2c_master_bus_rm_device(s_dev);
        s_dev = NULL;
    }
    return LGW_I2C_SUCCESS;
}

int i2c_linuxdev_read(int i2c_fd, uint8_t device_addr, uint8_t reg_addr, uint8_t *data)
{
    if (i2c_fd != I2C_FD || s_dev == NULL || device_addr != s_addr || data == NULL) {
        return LGW_I2C_ERROR;
    }
    return i2c_master_transmit_receive(s_dev, &reg_addr, 1, data, 1, I2C_TIMEOUT_MS) == ESP_OK
               ? LGW_I2C_SUCCESS : LGW_I2C_ERROR;
}

int i2c_linuxdev_write_buffer(int i2c_fd, uint8_t device_addr, uint8_t *buffer, uint8_t size)
{
    if (i2c_fd != I2C_FD || s_dev == NULL || device_addr != s_addr || buffer == NULL) {
        return LGW_I2C_ERROR;
    }
    return i2c_master_transmit(s_dev, buffer, size, I2C_TIMEOUT_MS) == ESP_OK ? LGW_I2C_SUCCESS : LGW_I2C_ERROR;
}

int i2c_linuxdev_write(int i2c_fd, uint8_t device_addr, uint8_t reg_addr, uint8_t data)
{
    uint8_t b[2] = {reg_addr, data};
    return i2c_linuxdev_write_buffer(i2c_fd, device_addr, b, 2);
}
