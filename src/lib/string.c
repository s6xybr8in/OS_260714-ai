#include <string.h>

void *memcpy(void *dest, const void *src, uint64_t n)
{
    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;
    for (uint64_t i = 0; i < n; i++) {
        d[i] = s[i];
    }
    return dest;
}

void *memset(void *dest, int val, uint64_t n)
{
    uint8_t *d = (uint8_t *)dest;
    for (uint64_t i = 0; i < n; i++) {
        d[i] = (uint8_t)val;
    }
    return dest;
}
