#include "progress.h"

#include <stdio.h>
#include <stdint.h>

#define BAR_WIDTH 30

static void format_size(uint64_t bytes, char *buf, int len)
{
    const char *units[] = { "B", "KB", "MB", "GB" };
    int    i   = 0;
    double val = (double)bytes;

    while (val >= 1024.0 && i < 3) {
        val /= 1024.0;
        i++;
    }

    snprintf(buf, len, "%.1f %s", val, units[i]);
}

void progress_render(uint64_t written, uint64_t total, double speed_mbs)
{
    if (total == 0) return;

    int    pct    = (int)((double)written / (double)total * 100.0);
    int    filled = (int)((double)written / (double)total * BAR_WIDTH);
    char   size_w[16], size_t[16];

    format_size(written, size_w, sizeof(size_w));
    format_size(total, size_t, sizeof(size_t));

    printf("\r\033[K  [");

    for (int i = 0; i < BAR_WIDTH; i++) {
        if (i < filled)        putchar('=');
        else if (i == filled)  putchar('>');
        else                   putchar(' ');
    }

    printf("] %3d%%  %s / %s  %.1f MB/s", pct, size_w, size_t, speed_mbs);
    fflush(stdout);
}

void progress_done(uint64_t total, double elapsed_sec)
{
    char size_buf[16];
    format_size(total, size_buf, sizeof(size_buf));

    printf("\r\033[K  [");
    for (int i = 0; i < BAR_WIDTH; i++) putchar('=');
    printf("] 100%%  %s  done in %.1fs\n", size_buf, elapsed_sec);
    fflush(stdout);
}
