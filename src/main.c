#include "fw_updater.h"
#include "usb_device.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(const char *program)
{
    fprintf(stderr,
            "Usage: %s --vid 0x1234 --pid 0xabcd --firmware firmware/dummy_fw.bin [--simulate]\n"
            "       %s 0x1234 0xabcd firmware/dummy_fw.bin [--simulate]\n",
            program,
            program);
}

static int parse_u16(const char *text, uint16_t *value)
{
    char *end = NULL;
    unsigned long parsed;

    errno = 0;
    parsed = strtoul(text, &end, 0);
    if (errno != 0 || end == text || *end != '\0' || parsed > 0xFFFFul) {
        return -1;
    }

    *value = (uint16_t)parsed;
    return 0;
}

int main(int argc, char **argv)
{
    const char *firmware_path = "firmware/dummy_fw.bin";
    uint16_t vid = 0;
    uint16_t pid = 0;
    int simulate = 0;
    usb_device_t device;
    fw_update_options_t options = {
        .chunk_size = 4096,
        .timeout_ms = 5000,
    };
    int rc;

    if (argc == 4 || argc == 5) {
        if (parse_u16(argv[1], &vid) != 0 || parse_u16(argv[2], &pid) != 0) {
            usage(argv[0]);
            return EXIT_FAILURE;
        }
        firmware_path = argv[3];
        if (argc == 5 && strcmp(argv[4], "--simulate") == 0) {
            simulate = 1;
        } else if (argc == 5) {
            usage(argv[0]);
            return EXIT_FAILURE;
        }
    } else {
        for (int idx = 1; idx < argc; ++idx) {
            if (strcmp(argv[idx], "--vid") == 0 && idx + 1 < argc) {
                if (parse_u16(argv[++idx], &vid) != 0) {
                    usage(argv[0]);
                    return EXIT_FAILURE;
                }
            } else if (strcmp(argv[idx], "--pid") == 0 && idx + 1 < argc) {
                if (parse_u16(argv[++idx], &pid) != 0) {
                    usage(argv[0]);
                    return EXIT_FAILURE;
                }
            } else if (strcmp(argv[idx], "--firmware") == 0 && idx + 1 < argc) {
                firmware_path = argv[++idx];
            } else if (strcmp(argv[idx], "--simulate") == 0) {
                simulate = 1;
            } else if (strcmp(argv[idx], "--help") == 0 || strcmp(argv[idx], "-h") == 0) {
                usage(argv[0]);
                return EXIT_SUCCESS;
            } else {
                usage(argv[0]);
                return EXIT_FAILURE;
            }
        }
    }

    if (vid == 0 || pid == 0) {
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    rc = usb_device_open(&device, vid, pid, simulate);
    if (rc != 0) {
        return EXIT_FAILURE;
    }

    rc = fw_updater_run(&device, firmware_path, &options);
    usb_device_close(&device);

    return rc == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
