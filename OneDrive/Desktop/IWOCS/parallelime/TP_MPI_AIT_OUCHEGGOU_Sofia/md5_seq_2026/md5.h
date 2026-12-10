#ifndef _MD5_H_
#define _MD5_H_
#include <stdint.h>
#include <stddef.h>
void md5sum(void *data, size_t length, uint8_t *digest);
#endif