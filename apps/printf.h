#pragma once
#include "apis.h"
#include <stdarg.h>
#include <string.h>
// 简易printf - by x7890
// 注意putch没有实现换行，因此printf也不支持换行

// %c     单个字符
// %s     字符串
// %Ns    字符串(居中对齐填充为N长度)
// %-Ns   字符串(左对齐填充为N长度)
// %+Ns   字符串(右对齐填充为N长度)
// %NX    N字符十六进制(大写) 必须指定N
// %Nd    N字符宽度的整数
// %N.Md  N字符宽度的整数(宽度不包括小数点)，其中最后M位表示小数
// %+N.Md 带+/-前缀的整数
int printf(const char *fmt, ...) {
    int slen = 0;
    va_list va;
    va_start(va, fmt);
    while (*fmt) {
        if (*fmt != '%') {
            putch(*fmt), slen += *fmt >= ' ';
        } else {
            int8_t width = 0;
            char pre = 0;
            int8_t preserved = -1;
            ++fmt;
            if (*fmt == '-' || *fmt == '+') pre = *fmt++;
            while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
            if (*fmt == '.' && *++fmt >= '0' && *fmt <= '9') preserved = *fmt++ - '0';
            switch (*fmt) {
                case 'c':
                    int32_t ch = va_arg(va, int);
                    putch(ch), slen++;
                    break;
                case 's':
                    const char *str = va_arg(va, const char*);
                    int8_t len = strlen(str), llen = 0, rlen = 0;
                    if (width > len) {
                        switch (pre) {
                            case '-': llen = width - len; break;
                            case '+': rlen = width - len; break;
                            default: rlen = (width - len) / 2; llen = width - len - rlen; break;
                        }
                    }
                    while (llen--) putch(' '), slen++;
                    while (*str) putch(*str++), slen++;
                    while (rlen--) putch(' '), slen++;
                    break;
                case 'X':
                    int32_t hex = va_arg(va, int);
                    do {
                        uint8_t dec = (hex >> 4*--width) & 0x0F;
                        putch(dec2hex(dec));
                        slen++;
                    } while (width);
                    break;
                case 'd':
                    int32_t x = va_arg(va, int);
                    if (pre == '+' && x >= 0) putch('+'), slen++;
                    if (x < 0) x = -x, putch('-'), slen++;
                    int8_t digits = 0;
                    int pow = 1;
                    int x2 = x;
                    do { 
                        x2 /= 10;
                        pow *= 10; 
                        digits++;
                    } while (x2);
                    while (digits < preserved + 1) {
                        digits++;
                        pow *= 10;
                    }
                    while (width > digits) {
                        putch(' '), slen++;
                        width--;
                    }
                    do {
                        pow /= 10;
                        putch(x / pow + '0'), slen++;
                        x %= pow;
                        if (--digits == preserved) putch('.'), slen++;
                    } while (digits);
                    break;
                default:
                    putch(*fmt), slen++;
                    break;
            }
        }
        fmt++;
    }
    va_end(va);
    return slen;
}

