/*
 * sx1302_hal stubs for a feature this gateway does not use: USB concentrators.
 */
#include "loragw_usb.h"
#include "sx1250_usb.h"
#include "sx1261_usb.h"

/* ---- USB concentrators: not supported ------------------------------------ */

int lgw_usb_open(const char *com_path, void **com_target_ptr)
{
    (void)com_path;
    (void)com_target_ptr;
    return LGW_USB_ERROR;
}

int lgw_usb_close(void *com_target)
{
    (void)com_target;
    return LGW_USB_ERROR;
}

int lgw_usb_w(void *com_target, uint8_t spi_mux_target, uint16_t address, uint8_t data)
{
    (void)com_target;
    (void)spi_mux_target;
    (void)address;
    (void)data;
    return LGW_USB_ERROR;
}

int lgw_usb_r(void *com_target, uint8_t spi_mux_target, uint16_t address, uint8_t *data)
{
    (void)com_target;
    (void)spi_mux_target;
    (void)address;
    (void)data;
    return LGW_USB_ERROR;
}

int lgw_usb_wb(void *com_target, uint8_t spi_mux_target, uint16_t address, const uint8_t *data,
               uint16_t size)
{
    (void)com_target;
    (void)spi_mux_target;
    (void)address;
    (void)data;
    (void)size;
    return LGW_USB_ERROR;
}

int lgw_usb_rb(void *com_target, uint8_t spi_mux_target, uint16_t address, uint8_t *data,
               uint16_t size)
{
    (void)com_target;
    (void)spi_mux_target;
    (void)address;
    (void)data;
    (void)size;
    return LGW_USB_ERROR;
}

int lgw_usb_rmw(void *com_target, uint16_t address, uint8_t offs, uint8_t leng, uint8_t data)
{
    (void)com_target;
    (void)address;
    (void)offs;
    (void)leng;
    (void)data;
    return LGW_USB_ERROR;
}

int lgw_usb_set_write_mode(lgw_com_write_mode_t write_mode)
{
    (void)write_mode;
    return LGW_USB_ERROR;
}

int lgw_usb_flush(void *com_target)
{
    (void)com_target;
    return LGW_USB_ERROR;
}

uint16_t lgw_usb_chunk_size(void)
{
    return 0;
}

int lgw_usb_get_temperature(void *com_target, float *temperature)
{
    (void)com_target;
    (void)temperature;
    return LGW_USB_ERROR;
}

int sx1250_usb_w(void *com_target, uint8_t spi_mux_target, sx1250_op_code_t op_code,
                 uint8_t *data, uint16_t size)
{
    (void)com_target;
    (void)spi_mux_target;
    (void)op_code;
    (void)data;
    (void)size;
    return LGW_USB_ERROR;
}

int sx1250_usb_r(void *com_target, uint8_t spi_mux_target, sx1250_op_code_t op_code,
                 uint8_t *data, uint16_t size)
{
    (void)com_target;
    (void)spi_mux_target;
    (void)op_code;
    (void)data;
    (void)size;
    return LGW_USB_ERROR;
}

int sx1261_usb_w(void *com_target, sx1261_op_code_t op_code, uint8_t *data, uint16_t size)
{
    (void)com_target;
    (void)op_code;
    (void)data;
    (void)size;
    return LGW_USB_ERROR;
}

int sx1261_usb_r(void *com_target, sx1261_op_code_t op_code, uint8_t *data, uint16_t size)
{
    (void)com_target;
    (void)op_code;
    (void)data;
    (void)size;
    return LGW_USB_ERROR;
}

int sx1261_usb_set_write_mode(lgw_com_write_mode_t write_mode)
{
    (void)write_mode;
    return LGW_USB_ERROR;
}

int sx1261_usb_flush(void *com_target)
{
    (void)com_target;
    return LGW_USB_ERROR;
}
