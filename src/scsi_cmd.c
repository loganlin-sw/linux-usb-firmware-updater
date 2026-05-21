#include "scsi_cmd.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

void scsi_build_inquiry(uint8_t cdb[SCSI_CDB_INQUIRY_LEN],
                        uint8_t allocation_length)
{
    memset(cdb, 0, SCSI_CDB_INQUIRY_LEN);
    cdb[0] = 0x12;
    cdb[4] = allocation_length;
}

int scsi_build_write_buffer(uint8_t cdb[SCSI_CDB_WRITE_BUFFER_LEN],
                            scsi_write_buffer_mode_t mode,
                            uint8_t buffer_id,
                            uint32_t buffer_offset,
                            uint32_t transfer_length)
{
    if (buffer_offset > 0xFFFFFFu || transfer_length > 0xFFFFFFu) {
        return -1;
    }

    memset(cdb, 0, SCSI_CDB_WRITE_BUFFER_LEN);
    cdb[0] = 0x3B;
    cdb[1] = (uint8_t)mode;
    cdb[2] = buffer_id;
    cdb[3] = (uint8_t)((buffer_offset >> 16) & 0xFF);
    cdb[4] = (uint8_t)((buffer_offset >> 8) & 0xFF);
    cdb[5] = (uint8_t)(buffer_offset & 0xFF);
    cdb[6] = (uint8_t)((transfer_length >> 16) & 0xFF);
    cdb[7] = (uint8_t)((transfer_length >> 8) & 0xFF);
    cdb[8] = (uint8_t)(transfer_length & 0xFF);
    return 0;
}

static void copy_ascii_field(char *dest,
                             size_t dest_size,
                             const uint8_t *src,
                             size_t src_size)
{
    size_t out = 0;

    if (dest_size == 0) {
        return;
    }

    for (size_t idx = 0; idx < src_size && out + 1 < dest_size; ++idx) {
        dest[out++] = isprint(src[idx]) ? (char)src[idx] : '.';
    }

    while (out > 0 && dest[out - 1] == ' ') {
        --out;
    }
    dest[out] = '\0';
}

void scsi_print_inquiry_response(const uint8_t *response, size_t length)
{
    char vendor[9] = {0};
    char product[17] = {0};
    char revision[5] = {0};

    if (response == NULL || length < SCSI_INQUIRY_RESPONSE_LEN) {
        printf("INQUIRY response unavailable or too short (%zu bytes)\n", length);
        return;
    }

    copy_ascii_field(vendor, sizeof(vendor), response + 8, 8);
    copy_ascii_field(product, sizeof(product), response + 16, 16);
    copy_ascii_field(revision, sizeof(revision), response + 32, 4);

    printf("Device: vendor=\"%s\" product=\"%s\" revision=\"%s\"\n",
           vendor,
           product,
           revision);
}
