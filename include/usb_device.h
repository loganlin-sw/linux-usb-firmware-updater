#ifndef USB_DEVICE_H
#define USB_DEVICE_H

#include <stddef.h>
#include <stdint.h>

#include <libusb.h>

typedef struct {
    libusb_context *ctx;
    libusb_device_handle *handle;
    uint16_t vid;
    uint16_t pid;
    uint8_t interface_number;
    uint8_t bulk_out_ep;
    uint8_t bulk_in_ep;
    int claimed;
    int simulate;
} usb_device_t;

int usb_device_open(usb_device_t *device,
                    uint16_t vid,
                    uint16_t pid,
                    int simulate);

void usb_device_close(usb_device_t *device);

int usb_device_bulk_write(usb_device_t *device,
                          const uint8_t *data,
                          int length,
                          unsigned int timeout_ms);

int usb_device_bulk_read(usb_device_t *device,
                         uint8_t *data,
                         int length,
                         unsigned int timeout_ms);

const char *usb_device_error_name(int code);

#endif
