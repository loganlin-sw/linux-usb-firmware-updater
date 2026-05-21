#ifndef SCSI_CMD_H
#define SCSI_CMD_H

#include <stddef.h>
#include <stdint.h>

#define SCSI_CDB_INQUIRY_LEN 6
#define SCSI_CDB_WRITE_BUFFER_LEN 10
#define SCSI_INQUIRY_RESPONSE_LEN 36

typedef enum {
    SCSI_WRITE_BUFFER_MODE_DOWNLOAD = 0x04,
    SCSI_WRITE_BUFFER_MODE_DOWNLOAD_SAVE = 0x05,
} scsi_write_buffer_mode_t;

void scsi_build_inquiry(uint8_t cdb[SCSI_CDB_INQUIRY_LEN],
                        uint8_t allocation_length);

int scsi_build_write_buffer(uint8_t cdb[SCSI_CDB_WRITE_BUFFER_LEN],
                            scsi_write_buffer_mode_t mode,
                            uint8_t buffer_id,
                            uint32_t buffer_offset,
                            uint32_t transfer_length);

void scsi_print_inquiry_response(const uint8_t *response, size_t length);

#endif
