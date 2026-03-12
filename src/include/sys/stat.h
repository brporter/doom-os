#ifndef _SYS_STAT_H
#define _SYS_STAT_H
#include <stdint.h>
struct stat {
    uint32_t st_size;
};
static inline int stat(const char *path, struct stat *buf) {
    (void)path; (void)buf;
    return -1;
}
#define mkdir(path, mode) (-1)
#endif
