#include "device.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <stdint.h>

#define SYS_PATH_MAX 320

static int read_sys_str(const char *path, char *buf, int len)
{
    FILE *f = fopen(path, "r");
    if (!f) return -1;

    if (!fgets(buf, len, f)) {
        fclose(f);
        return -1;
    }

    buf[strcspn(buf, "\n")] = '\0';
    fclose(f);
    return 0;
}

static uint64_t read_sys_u64(const char *path)
{
    char buf[32];
    if (read_sys_str(path, buf, sizeof(buf)) < 0) return 0;
    return strtoull(buf, NULL, 10);
}

static int is_whole_disk(const char *name)
{
    const char *p = name + strlen(name) - 1;
    while (p > name && *p >= '0' && *p <= '9') p--;
    return (*p < '0' || *p > '9');
}

int device_is_mounted(const char *path)
{
    FILE *f = fopen("/proc/mounts", "r");
    if (!f) return 0;

    char line[512];
    int  found = 0;

    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, path, strlen(path)) == 0) {
            found = 1;
            break;
        }
    }

    fclose(f);
    return found;
}

int device_is_valid(const char *path)
{
    if (!path || path[0] == '\0') return 0;
    if (strncmp(path, "/dev/", 5) != 0) return 0;

    char sys_path[SYS_PATH_MAX];
    snprintf(sys_path, sizeof(sys_path), "/sys/block/%s", path + 5);

    DIR *d = opendir(sys_path);
    if (!d) return 0;
    closedir(d);
    return 1;
}

int device_list(DeviceList *out)
{
    out->count = 0;

    DIR *dir = opendir("/sys/block");
    if (!dir) return -1;

    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL && out->count < DEVICES_MAX) {
        const char *name = entry->d_name;

        if (name[0] == '.') continue;
        if (!is_whole_disk(name)) continue;

        char path[SYS_PATH_MAX];

        snprintf(path, sizeof(path), "/sys/block/%s/size", name);
        uint64_t sectors = read_sys_u64(path);
        uint64_t size    = sectors * 512;

        if (size == 0) continue;

        Device *dev = &out->items[out->count];

        snprintf(dev->name, DEVICE_NAME_MAX, "%s", name);
        snprintf(dev->path, sizeof(dev->path), "/dev/%s", name);

        snprintf(path, sizeof(path), "/sys/block/%s/removable", name);
        dev->removable = (int)read_sys_u64(path);

        snprintf(path, sizeof(path), "/sys/block/%s/device/model", name);
        if (read_sys_str(path, dev->model, DEVICE_MODEL_MAX) < 0)
            snprintf(dev->model, DEVICE_MODEL_MAX, "Unknown");

        dev->size_bytes = size;
        dev->mounted    = device_is_mounted(dev->path);

        out->count++;
    }

    closedir(dir);
    return 0;
}

void device_format_size(uint64_t bytes, char *buf, int buf_len)
{
    const char *units[] = { "B", "KB", "MB", "GB", "TB" };
    int    i   = 0;
    double val = (double)bytes;

    while (val >= 1024.0 && i < 4) {
        val /= 1024.0;
        i++;
    }

    snprintf(buf, buf_len, "%.1f %s", val, units[i]);
}
