#include "print.h"
#include "io.h"
#include <stdarg.h>
#include <stdbool.h>
#define PORT 0x3f8 // COM1 시리얼 포트 주소
#define BUF_MAX 16

// 전송 버퍼가 비었는지 확인
int is_transmit_empty()
{
    return inb(PORT + 5) & 0x20;
}

// 문자 하나 출력
void write_serial(char a)
{
    while (is_transmit_empty() == 0)
        ; // 비워질 때까지 대기
    outb(PORT, a);
}

// 문자열 출력
void print(char *str)
{
    for (int i = 0; str[i] != '\0'; i++) {
        write_serial(str[i]);
    }
}

void print_int(int32_t val)
{
    char buf[BUF_MAX];
    if (val == 0) {
        write_serial('0');
        return;
    }

    int i = 0;
    while (val > 0) {
        buf[i++] = (val % 10) + '0';
        val /= 10;
    }
    while (i--) {
        write_serial(buf[i]);
    }
}
void print_hex(uint32_t val)
{
    if (val == 0) {
        write_serial('0');
        return;
    }
    char table[] = "0123456789ABCDEF";
    char buf[BUF_MAX];
    int i = 0;
    while (val > 0) {
        buf[i++] = table[(val % 16)];
        val /= 16;
    }
    while (i--) {
        write_serial(buf[i]);
    }
}

// higher-half 커널 가상주소(0xFFFFFFFF80000000대) 같은 64비트 값을 그대로
// 찍어보기 위한 버전. (print_hex는 32비트라 상위 비트가 잘려나간다)
void print_hex64(uint64_t val)
{
    if (val == 0) {
        write_serial('0');
        return;
    }
    char table[] = "0123456789ABCDEF";
    char buf[16];
    int i = 0;
    while (val > 0) {
        buf[i++] = table[(val % 16)];
        val /= 16;
    }
    while (i--) {
        write_serial(buf[i]);
    }
}

void printf(char *str, ...)
{
    // x86_64 SysV 호출 규약에서는 가변 인자가 레지스터로 전달되므로
    // (32비트 cdecl 때 쓰던) 스택 포인터 연산 트릭이 아니라 stdarg를 사용한다.
    va_list args;
    va_start(args, str);

    while (*str != 0) {
        if (*str == '%') {
            str++;
            switch (*str) {
            case 'd':
                print_int(va_arg(args, int));
                break;
            case 'x':
                print_hex(va_arg(args, uint32_t));
                break;
            case 's':
                print(va_arg(args, char *));
                break;
            case 'c':
                write_serial((char)va_arg(args, int));
                break;
            case 'l':
                str++;
                if (*str == 'x') {
                    print_hex64(va_arg(args, uint64_t));
                }
                break;
            default:
                write_serial(*str);
                break;
            }
        } else {
            write_serial(*str);
        }
        str++;
    }

    va_end(args);
}