#include "flash.h"

#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <time.h>
#include <string.h>
#include <errno.h>

#define CHUNK_SIZE (4 * 1024 * 1024)

static double now_sec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

FlashResult flash_write(const FlashConfig *cfg)
{
    int src = open(cfg->src_path, O_RDONLY);
    if (src < 0) return FLASH_ERR_SRC_OPEN;

    struct stat st;
    if (fstat(src, &st) < 0) {
        close(src);
        return FLASH_ERR_SRC_STAT;
    }

    uint64_t total = (uint64_t)st.st_size;

    int dst = open(cfg->dst_path, O_WRONLY | O_SYNC);
    if (dst < 0) {
        close(src);
        return FLASH_ERR_DST_OPEN;
    }

    static char buf[CHUNK_SIZE];

    uint64_t written   = 0;
    double   t_start   = now_sec();
    double   t_last    = t_start;
    uint64_t w_last    = 0;
    double   speed_mbs = 0.0;

    while (written < total) {
        ssize_t r = read(src, buf, sizeof(buf));

        if (r < 0) {
            close(src);
            close(dst);
            return FLASH_ERR_READ;
        }

        if (r == 0) break;

        ssize_t w = write(dst, buf, (size_t)r);

        if (w != r) {
            close(src);
            close(dst);
            return FLASH_ERR_WRITE;
        }

        written += (uint64_t)w;

        double t_now = now_sec();
        double dt    = t_now - t_last;

        if (dt >= 0.5) {
            speed_mbs = (double)(written - w_last) / dt / (1024.0 * 1024.0);
            t_last    = t_now;
            w_last    = written;
        }

        if (cfg->on_progress)
            cfg->on_progress(written, total, speed_mbs, cfg->userdata);
    }

    if (fsync(dst) < 0) {
        close(src);
        close(dst);
        return FLASH_ERR_SYNC;
    }

    close(src);
    close(dst);
    return FLASH_OK;
}

const char *flash_result_str(FlashResult r)
{
    switch (r) {
    case FLASH_OK:          return "Success";
    case FLASH_ERR_SRC_OPEN: return "Cannot open source file";
    case FLASH_ERR_DST_OPEN: return "Cannot open destination device (root required?)";
    case FLASH_ERR_SRC_STAT: return "Cannot stat source file";
    case FLASH_ERR_READ:    return "Read error on source";
    case FLASH_ERR_WRITE:   return "Write error on device";
    case FLASH_ERR_SYNC:    return "Sync failed";
    }
    return "Unknown error";
}
