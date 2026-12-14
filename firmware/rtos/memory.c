#include "string.h"
void *memcpy(void *dst, const void *src, size_t n) {
    unsigned char *d = dst;
    const unsigned char *s = src;
    while (n--) *d++ = *s++;
    return dst;
}
void *memset(void *dst, int byte, size_t n) {
    unsigned char *d = dst;
    while (n--) *d++ = (unsigned char)byte;
    return dst;
}
void __aeabi_memcpy(void *dst, const void *src, size_t n) { memcpy(dst, src, n); }
void __aeabi_memclr4(void *dst, size_t n) { memset(dst, 0, n); }
