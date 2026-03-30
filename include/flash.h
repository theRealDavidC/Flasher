#ifndef FLASH_H
#define FLASH_H

#include <stdint.h>

typedef void (*flash_progress_fn)(uint64_t written, uint64_t total, double speed_mbs, void *userdata);

typedef struct {
    const char       *src_path;
    const char       *dst_path;
    flash_progress_fn on_progress;
    void             *userdata;
} FlashConfig;

typedef enum {
    FLASH_OK = 0,
    FLASH_ERR_SRC_OPEN,
    FLASH_ERR_DST_OPEN,
    FLASH_ERR_SRC_STAT,
    FLASH_ERR_READ,
    FLASH_ERR_WRITE,
    FLASH_ERR_SYNC,
} FlashResult;

FlashResult  flash_write(const FlashConfig *cfg);
const char  *flash_result_str(FlashResult r);

#endif
