#ifndef DEVICE_H
#define DEVICE_H

#include <stdint.h>

#define DEVICE_NAME_MAX  64
#define DEVICE_MODEL_MAX 128
#define DEVICES_MAX      32

typedef struct {
    char     name[DEVICE_NAME_MAX];
    char     path[DEVICE_NAME_MAX + 5];
    char     model[DEVICE_MODEL_MAX];
    uint64_t size_bytes;
    int      removable;
    int      mounted;
} Device;

typedef struct {
    Device items[DEVICES_MAX];
    int    count;
} DeviceList;

int  device_list(DeviceList *out);
int  device_is_valid(const char *path);
int  device_is_mounted(const char *path);
void device_format_size(uint64_t bytes, char *buf, int buf_len);

#endif
