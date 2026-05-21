#include "fw_updater.h"

#include "scsi_cmd.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEFAULT_CHUNK_SIZE 4096u
#define DEFAULT_TIMEOUT_MS 5000u

static int send_inquiry(usb_device_t *device, unsigned int timeout_ms)
{
    uint8_t cdb[SCSI_CDB_INQUIRY_LEN];
    uint8_t response[SCSI_INQUIRY_RESPONSE_LEN];
    int rc;

    scsi_build_inquiry(cdb, sizeof(response));

    rc = usb_device_bulk_write(device, cdb, sizeof(cdb), timeout_ms);
    if (rc < 0) {
        fprintf(stderr, "Failed to send INQUIRY CDB: %s\n", usb_device_error_name(rc));
        return rc;
    }

    rc = usb_device_bulk_read(device, response, sizeof(response), timeout_ms);
    if (rc < 0) {
        fprintf(stderr, "Failed to read INQUIRY response: %s\n", usb_device_error_name(rc));
        return rc;
    }

    scsi_print_inquiry_response(response, (size_t)rc);
    return 0;
}

static int send_write_buffer_chunk(usb_device_t *device,
                                   const uint8_t *data,
                                   size_t length,
                                   uint32_t offset,
                                   unsigned int timeout_ms)
{
    uint8_t cdb[SCSI_CDB_WRITE_BUFFER_LEN];
    int rc;

    rc = scsi_build_write_buffer(cdb,
                                 SCSI_WRITE_BUFFER_MODE_DOWNLOAD,
                                 0,
                                 offset,
                                 (uint32_t)length);
    if (rc != 0) {
        fprintf(stderr, "Invalid WRITE BUFFER range offset=%u length=%zu\n", offset, length);
        return -1;
    }

    rc = usb_device_bulk_write(device, cdb, sizeof(cdb), timeout_ms);
    if (rc < 0) {
        fprintf(stderr, "Failed to send WRITE BUFFER CDB: %s\n", usb_device_error_name(rc));
        return rc;
    }

    rc = usb_device_bulk_write(device, data, (int)length, timeout_ms);
    if (rc < 0) {
        fprintf(stderr, "Failed to send firmware chunk: %s\n", usb_device_error_name(rc));
        return rc;
    }
    if ((size_t)rc != length) {
        fprintf(stderr, "Short firmware transfer: sent %d of %zu bytes\n", rc, length);
        return -1;
    }

    return 0;
}

static long file_size(FILE *file)
{
    long size;

    if (fseek(file, 0, SEEK_END) != 0) {
        return -1;
    }

    size = ftell(file);
    if (size < 0) {
        return -1;
    }

    if (fseek(file, 0, SEEK_SET) != 0) {
        return -1;
    }

    return size;
}

int fw_updater_run(usb_device_t *device,
                   const char *firmware_path,
                   const fw_update_options_t *options)
{
    const size_t chunk_size = options != NULL && options->chunk_size > 0
                                  ? options->chunk_size
                                  : DEFAULT_CHUNK_SIZE;
    const unsigned int timeout_ms = options != NULL && options->timeout_ms > 0
                                        ? options->timeout_ms
                                        : DEFAULT_TIMEOUT_MS;
    FILE *file = NULL;
    uint8_t *buffer = NULL;
    long total_size;
    size_t total_sent = 0;
    int rc = 0;

    if (device == NULL || firmware_path == NULL) {
        return -1;
    }

    if (chunk_size > 0xFFFFFFu) {
        fprintf(stderr, "chunk_size %zu exceeds 24-bit WRITE BUFFER field limit\n", chunk_size);
        return -1;
    }

    file = fopen(firmware_path, "rb");
    if (file == NULL) {
        fprintf(stderr, "Failed to open firmware \"%s\": %s\n", firmware_path, strerror(errno));
        return -1;
    }

    total_size = file_size(file);
    if (total_size <= 0 || total_size > 0xFFFFFF) {
        fprintf(stderr, "Firmware size must be between 1 byte and 16 MiB-1; got %ld\n", total_size);
        fclose(file);
        return -1;
    }

    buffer = malloc(chunk_size);
    if (buffer == NULL) {
        fprintf(stderr, "Failed to allocate %zu-byte transfer buffer\n", chunk_size);
        fclose(file);
        return -1;
    }

    rc = send_inquiry(device, timeout_ms);
    if (rc != 0) {
        goto cleanup;
    }

    printf("Starting firmware transfer: %ld bytes, chunk=%zu bytes\n", total_size, chunk_size);

    while (total_sent < (size_t)total_size) {
        size_t remaining = (size_t)total_size - total_sent;
        size_t to_read = remaining < chunk_size ? remaining : chunk_size;
        size_t read_count = fread(buffer, 1, to_read, file);
        int percent;

        if (read_count != to_read) {
            fprintf(stderr, "Failed to read firmware at offset %zu\n", total_sent);
            rc = -1;
            goto cleanup;
        }

        rc = send_write_buffer_chunk(device,
                                     buffer,
                                     read_count,
                                     (uint32_t)total_sent,
                                     timeout_ms);
        if (rc != 0) {
            goto cleanup;
        }

        total_sent += read_count;
        percent = (int)((total_sent * 100u) / (size_t)total_size);
        printf("\rProgress: %3d%% (%zu/%ld bytes)", percent, total_sent, total_size);
        fflush(stdout);
    }

    printf("\nFirmware transfer complete\n");

cleanup:
    free(buffer);
    fclose(file);
    return rc;
}
