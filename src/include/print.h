#ifndef PRINT_H
#define PRINT_H
#include <stdint.h>
int is_transmit_empty();
void write_serial(char a);
void print(char *str);
void printf(char *format, ...);
void print_int(int32_t val);
void print_hex(uint32_t val);
void print_hex64(uint64_t val);
#endif