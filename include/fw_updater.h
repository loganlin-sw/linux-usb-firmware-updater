#ifndef FW_UPDATER_H
#define FW_UPDATER_H

#include <stddef.h>
#include <stdint.h>

#include "usb_device.h"

typedef struct {
    size_t chunk_size;
    unsigned int timeout_ms;
} fw_update_options_t;

int fw_updater_run(usb_device_t *device,
                   const char *firmware_path,
                   const fw_update_options_t *options);

#endif
