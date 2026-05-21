#include "usb_device.h"

#include "scsi_cmd.h"

#include <stdio.h>
#include <string.h>

#define USB_DEFAULT_INTERFACE 0

static void reset_device(usb_device_t *device)
{
    memset(device, 0, sizeof(*device));
    device->bulk_out_ep = 0x02;
    device->bulk_in_ep = 0x81;
}

static int find_bulk_endpoints(usb_device_t *device)
{
    libusb_device *raw_device = libusb_get_device(device->handle);
    struct libusb_config_descriptor *config = NULL;
    int rc = libusb_get_active_config_descriptor(raw_device, &config);

    if (rc != LIBUSB_SUCCESS) {
        return rc;
    }

    for (uint8_t interface_idx = 0; interface_idx < config->bNumInterfaces; ++interface_idx) {
        const struct libusb_interface *interface = &config->interface[interface_idx];
        for (int alt_idx = 0; alt_idx < interface->num_altsetting; ++alt_idx) {
            const struct libusb_interface_descriptor *alt = &interface->altsetting[alt_idx];
            uint8_t in_ep = 0;
            uint8_t out_ep = 0;

            for (uint8_t ep_idx = 0; ep_idx < alt->bNumEndpoints; ++ep_idx) {
                const struct libusb_endpoint_descriptor *ep = &alt->endpoint[ep_idx];
                uint8_t type = ep->bmAttributes & LIBUSB_TRANSFER_TYPE_MASK;

                if (type != LIBUSB_TRANSFER_TYPE_BULK) {
                    continue;
                }
                if ((ep->bEndpointAddress & LIBUSB_ENDPOINT_DIR_MASK) == LIBUSB_ENDPOINT_IN) {
                    in_ep = ep->bEndpointAddress;
                } else {
                    out_ep = ep->bEndpointAddress;
                }
            }

            if (in_ep != 0 && out_ep != 0) {
                device->interface_number = alt->bInterfaceNumber;
                device->bulk_in_ep = in_ep;
                device->bulk_out_ep = out_ep;
                libusb_free_config_descriptor(config);
                return LIBUSB_SUCCESS;
            }
        }
    }

    libusb_free_config_descriptor(config);
    return LIBUSB_ERROR_NOT_FOUND;
}

int usb_device_open(usb_device_t *device,
                    uint16_t vid,
                    uint16_t pid,
                    int simulate)
{
    int rc;

    if (device == NULL) {
        return LIBUSB_ERROR_INVALID_PARAM;
    }

    reset_device(device);
    device->vid = vid;
    device->pid = pid;
    device->simulate = simulate;
    device->interface_number = USB_DEFAULT_INTERFACE;

    if (simulate) {
        printf("Simulation mode: using virtual USB device %04x:%04x\n", vid, pid);
        return LIBUSB_SUCCESS;
    }

    rc = libusb_init(&device->ctx);
    if (rc != LIBUSB_SUCCESS) {
        fprintf(stderr, "libusb_init failed: %s\n", libusb_error_name(rc));
        return rc;
    }

    device->handle = libusb_open_device_with_vid_pid(device->ctx, vid, pid);
    if (device->handle == NULL) {
        fprintf(stderr, "USB device %04x:%04x not found\n", vid, pid);
        usb_device_close(device);
        return LIBUSB_ERROR_NO_DEVICE;
    }

    rc = find_bulk_endpoints(device);
    if (rc != LIBUSB_SUCCESS) {
        fprintf(stderr, "Failed to find bulk IN/OUT endpoints: %s\n", libusb_error_name(rc));
        usb_device_close(device);
        return rc;
    }

    if (libusb_kernel_driver_active(device->handle, device->interface_number) == 1) {
        rc = libusb_detach_kernel_driver(device->handle, device->interface_number);
        if (rc != LIBUSB_SUCCESS) {
            fprintf(stderr, "Failed to detach kernel driver: %s\n", libusb_error_name(rc));
            usb_device_close(device);
            return rc;
        }
    }

    rc = libusb_claim_interface(device->handle, device->interface_number);
    if (rc != LIBUSB_SUCCESS) {
        fprintf(stderr, "Failed to claim interface %u: %s\n",
                device->interface_number,
                libusb_error_name(rc));
        usb_device_close(device);
        return rc;
    }

    device->claimed = 1;
    printf("Opened USB device %04x:%04x bulk_out=0x%02x bulk_in=0x%02x interface=%u\n",
           vid,
           pid,
           device->bulk_out_ep,
           device->bulk_in_ep,
           device->interface_number);
    return LIBUSB_SUCCESS;
}

void usb_device_close(usb_device_t *device)
{
    if (device == NULL) {
        return;
    }

    if (device->handle != NULL && device->claimed) {
        libusb_release_interface(device->handle, device->interface_number);
        device->claimed = 0;
    }

    if (device->handle != NULL) {
        libusb_close(device->handle);
        device->handle = NULL;
    }

    if (device->ctx != NULL) {
        libusb_exit(device->ctx);
        device->ctx = NULL;
    }
}

int usb_device_bulk_write(usb_device_t *device,
                          const uint8_t *data,
                          int length,
                          unsigned int timeout_ms)
{
    int transferred = 0;
    int rc;

    if (device == NULL || data == NULL || length < 0) {
        return LIBUSB_ERROR_INVALID_PARAM;
    }

    if (device->simulate) {
        (void)timeout_ms;
        return length;
    }

    rc = libusb_bulk_transfer(device->handle,
                              device->bulk_out_ep,
                              (unsigned char *)data,
                              length,
                              &transferred,
                              timeout_ms);
    if (rc != LIBUSB_SUCCESS) {
        fprintf(stderr, "Bulk OUT transfer failed: %s\n", libusb_error_name(rc));
        return rc;
    }

    return transferred;
}

int usb_device_bulk_read(usb_device_t *device,
                         uint8_t *data,
                         int length,
                         unsigned int timeout_ms)
{
    int transferred = 0;
    int rc;

    if (device == NULL || data == NULL || length < 0) {
        return LIBUSB_ERROR_INVALID_PARAM;
    }

    if (device->simulate) {
        /* Simplified: always return a canned INQUIRY response regardless of
         * the preceding CDB.  Sufficient for the single-phase demo flow. */
        static const uint8_t inquiry[SCSI_INQUIRY_RESPONSE_LEN] = {
            0x00, 0x80, 0x06, 0x02, 31, 0x00, 0x00, 0x00,
            'D', 'E', 'M', 'O', 'U', 'S', 'B', ' ',
            'F', 'W', ' ', 'U', 'P', 'D', 'A', 'T', 'E', 'R', ' ', ' ', ' ', ' ', ' ', ' ',
            '0', '0', '1', '0'
        };
        int bytes = length < SCSI_INQUIRY_RESPONSE_LEN ? length : SCSI_INQUIRY_RESPONSE_LEN;
        memcpy(data, inquiry, (size_t)bytes);
        (void)timeout_ms;
        return bytes;
    }

    rc = libusb_bulk_transfer(device->handle,
                              device->bulk_in_ep,
                              data,
                              length,
                              &transferred,
                              timeout_ms);
    if (rc != LIBUSB_SUCCESS) {
        fprintf(stderr, "Bulk IN transfer failed: %s\n", libusb_error_name(rc));
        return rc;
    }

    return transferred;
}

const char *usb_device_error_name(int code)
{
    if (code >= 0) {
        return "SUCCESS";
    }
    return libusb_error_name(code);
}
