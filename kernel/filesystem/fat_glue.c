#include "fat.h"
#include <system.h>
#include <stdbool.h>

extern void ata_read_sector(uint32_t lba, uint8_t *buffer);
extern void ata_write_sector(uint32_t lba, uint8_t *buffer);

static bool disk_read(uint8_t *buf, uint32_t sect) {
    ata_read_sector(sect, buf);
    return true;
}

static bool disk_write(const uint8_t *buf, uint32_t sect) {
    ata_write_sector(sect, (uint8_t *)buf);
    return true;
}

static DiskOps ops = { .read = disk_read, .write = disk_write };
static Fat fs;

int fs_init(void) {
    if (fat_probe(&ops, 0) != FAT_ERR_NONE) {
        print_string("\nFAT: probe failed", red);
        return 0;
    }
    if (fat_mount(&ops, 0, &fs, "mnt") != FAT_ERR_NONE) {
        print_string("\nFAT: mount failed", red);
        return 0;
    }
    return 1;
}

