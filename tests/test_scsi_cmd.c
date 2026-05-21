#include "scsi_cmd.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_inquiry(void)
{
    uint8_t cdb[SCSI_CDB_INQUIRY_LEN];

    scsi_build_inquiry(cdb, 36);

    assert(cdb[0] == 0x12);
    assert(cdb[1] == 0x00);
    assert(cdb[2] == 0x00);
    assert(cdb[3] == 0x00);
    assert(cdb[4] == 36);
    assert(cdb[5] == 0x00);
}

static void test_write_buffer(void)
{
    uint8_t cdb[SCSI_CDB_WRITE_BUFFER_LEN];
    int rc = scsi_build_write_buffer(cdb,
                                     SCSI_WRITE_BUFFER_MODE_DOWNLOAD,
                                     2,
                                     0x001234,
                                     0x000800);

    assert(rc == 0);
    assert(cdb[0] == 0x3B);
    assert(cdb[1] == 0x04);
    assert(cdb[2] == 0x02);
    assert(cdb[3] == 0x00);
    assert(cdb[4] == 0x12);
    assert(cdb[5] == 0x34);
    assert(cdb[6] == 0x00);
    assert(cdb[7] == 0x08);
    assert(cdb[8] == 0x00);
    assert(cdb[9] == 0x00);
}

static void test_write_buffer_range_check(void)
{
    uint8_t cdb[SCSI_CDB_WRITE_BUFFER_LEN];

    assert(scsi_build_write_buffer(cdb,
                                   SCSI_WRITE_BUFFER_MODE_DOWNLOAD,
                                   0,
                                   0x1000000,
                                   1) != 0);
    assert(scsi_build_write_buffer(cdb,
                                   SCSI_WRITE_BUFFER_MODE_DOWNLOAD,
                                   0,
                                   0,
                                   0x1000000) != 0);
}

int main(void)
{
    test_inquiry();
    test_write_buffer();
    test_write_buffer_range_check();
    puts("SCSI command tests passed");
    return 0;
}
