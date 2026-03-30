#ifndef PROGRESS_H
#define PROGRESS_H

#include <stdint.h>

void progress_render(uint64_t written, uint64_t total, double speed_mbs);
void progress_done(uint64_t total, double elapsed_sec);

#endif
