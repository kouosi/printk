// NOTE: Unimplemented format specifiers: f F e E g G a A n, length: L
// https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3220.pdf#subsection.7.23.6
// https://cplusplus.com/reference/cstdio/printf/

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define STRING_LEN_MAX 1u << 16u
#define NULL_STR "(null)"
#define NULL_STR_LEN ((sizeof(NULL_STR) / sizeof(char)) - 1)

#define debug(fmt, ...) printf("\033[1;31m" fmt "\033[0m\n" __VA_OPT__(,) __VA_ARGS__);

struct stream {
    size_t cap;
    size_t used;
    char *buf;
    int (*putch)(struct stream *, char); // writes to buf, or to logical stream ret -1 on err
    int (*flush)(struct stream *, char); // writes to logical stream ret -1 on err
};

static inline
int isdigit(char c) {
    return (c >= '0') && (c <= '9');
}

size_t strnlen(const char *s, size_t maxlen) {
    size_t l = 0;
    for (; maxlen && *s; l++, maxlen--);
    return l;
}

static
unsigned long long str_to_ulonglong(const char *restrict *sp) {
    unsigned long long v = 0llu;
    while (isdigit(**sp)) {
        v = (v * 10u) + (unsigned long long)(*(*sp)++ - '0');
    }
    return v;
}

static
unsigned int str_to_uint(const char *restrict *sp) {
    return (unsigned int)str_to_ulonglong(sp);
}

enum {
    FMT_LEN_NONE = 0,
    FMT_LEN_H,
    FMT_LEN_HH,
    FMT_LEN_L,
    FMT_LEN_LL,
    FMT_LEN_J,
    FMT_LEN_Z,
    FMT_LEN_T,
};

#define FMT_FLAG_LEFT_JUSTIFY (1 << 1)
#define FMT_FLAG_FORCE_PLUS (1 << 2)
#define FMT_FLAG_SPACE (1 << 3)
#define FMT_FLAG_HASH (1 << 4)
#define FMT_FLAG_ZERO_PAD (1 << 5)
#define FMT_FLAG_PRECISION (1 << 6)

static
void print_signed_number(struct stream *stream, uint32_t flags, uint32_t width,
                 uint32_t precision, int64_t num, uint8_t base, bool is_upper) {
    if (!stream || base < 2 || base > 16)
        return;
    char buf[64];
    char sign = 0;
    const char *digits = is_upper ? "0123456789ABCDEF" : "0123456789abcdef";
    size_t len = 0;

    uint64_t abs_num;
    if (num < 0) {
        sign = '-';
        abs_num = (num == INT64_MIN) ? (uint64_t)INT64_MAX + 1 : (uint64_t)(-num);
    } else {
        abs_num = (uint64_t)num;
        if (flags & FMT_FLAG_FORCE_PLUS)
            sign = '+';
        else if (flags & FMT_FLAG_SPACE)
            sign = ' ';
    }
    if (abs_num == 0) {
        buf[len++] = '0';
    } else {
        uint64_t temp = abs_num;
        while (temp > 0) {
            buf[len] = digits[temp % base];
            temp /= base;
            len++;
        }
    }
    size_t num_digits = len;
    if (flags & FMT_FLAG_PRECISION) {
        num_digits = (precision > num_digits) ? precision : num_digits;
        if (abs_num == 0 && precision == 0) {
            num_digits = 0;
            len = 0;
        }
    }
    size_t sign_len = sign ? 1 : 0;
    char pad_char = ' ';
    size_t pad_count = 0;
    if (width > sign_len + num_digits) {
        pad_count = width - (sign_len + num_digits);
        if ((flags & FMT_FLAG_ZERO_PAD) && !(flags & FMT_FLAG_LEFT_JUSTIFY) && !(flags & FMT_FLAG_PRECISION))
            pad_char = '0';
    }
    if (!(flags & FMT_FLAG_LEFT_JUSTIFY) && pad_char == ' ')
        for (size_t j = 0; j < pad_count; j++)
            stream->putch(stream, ' ');
    if (sign)
        stream->putch(stream, sign);
    if (!(flags & FMT_FLAG_LEFT_JUSTIFY) && pad_char == '0')
        for (size_t j = 0; j < pad_count; j++)
            stream->putch(stream, '0');
    for (size_t j = len; j < num_digits; j++)
        stream->putch(stream, '0');
    for (size_t j = len; j > 0; j--)
        stream->putch(stream, buf[j - 1]);
    if (flags & FMT_FLAG_LEFT_JUSTIFY)
        for (size_t j = 0; j < pad_count; j++)
            stream->putch(stream, ' ');
}

static
void print_unsigned_number(struct stream *stream, uint32_t flags, uint32_t width,
                 uint32_t precision, uint64_t num, uint8_t base, bool is_upper) {
    if (!stream || base < 2 || base > 16)
        return;
    char buf[64];
    char pref[2];
    const char *digits = is_upper ? "0123456789ABCDEF" : "0123456789abcdef";
    size_t len = 0;
    if (num == 0) {
        buf[len++] = '0';
    } else {
        uint64_t temp = num;
        while (temp > 0) {
            buf[len] = digits[temp % base];
            temp /= base;
            len++;
        }
    }
    size_t pref_len = 0;
    if ((flags & FMT_FLAG_HASH) && num != 0) {
        pref[0] = '0';
        if (base == 2) {
            pref[1] = is_upper ? 'B' : 'b';
            pref_len = 2;
        } else if (base == 8) {
            if (buf[len - 1] != '0')
                pref_len = 1;
        } else if (base == 16) {
            pref[1] = is_upper ? 'X' : 'x';
            pref_len = 2;
        }
    }
    size_t num_digits = len;
    if (flags & FMT_FLAG_PRECISION) {
        num_digits = (precision > num_digits) ? precision : num_digits;
        if (num == 0 && precision == 0) {
            num_digits = 0;
            len = 0;
        }
    }
    char pad_char = ' ';
    size_t pad_count = 0;
    if (width > pref_len + num_digits) {
        pad_count = width - (pref_len + num_digits);
        if ((flags & FMT_FLAG_ZERO_PAD) && !(flags & FMT_FLAG_LEFT_JUSTIFY) && !(flags & FMT_FLAG_PRECISION))
            pad_char = '0';
    }
    if (!(flags & FMT_FLAG_LEFT_JUSTIFY) && pad_char == ' ')
        for (size_t j = 0; j < pad_count; j++)
            stream->putch(stream, ' ');
    for (size_t j = 0; j < pref_len; j++)
        stream->putch(stream, pref[j]);
    if (!(flags & FMT_FLAG_LEFT_JUSTIFY) && pad_char == '0')
        for (size_t j = 0; j < pad_count; j++)
            stream->putch(stream, '0');
    for (size_t j = len; j < num_digits; j++)
        stream->putch(stream, '0');
    for (size_t j = len; j > 0; j--)
        stream->putch(stream, buf[j - 1]);
    if (flags & FMT_FLAG_LEFT_JUSTIFY)
        for (size_t j = 0; j < pad_count; j++)
            stream->putch(stream, ' ');
}

static
void print_string(struct stream *stream, uint32_t flags, uint32_t width,
                         uint32_t precision, const char *s) {
    bool is_null = false;
    if (!s) {
        is_null = true;
        s = NULL_STR;
    }
    size_t len = strnlen(s, precision ? (size_t)precision : STRING_LEN_MAX);
    len = (flags & FMT_FLAG_PRECISION && precision < len) ? precision : len;
    if (!(flags & FMT_FLAG_LEFT_JUSTIFY))
        for (size_t i = len; i < width; i++)
            stream->putch(stream, ' ');
    if (is_null && len < NULL_STR_LEN)
        s = "";
    for (size_t i = len;*s && i; s++, i--)
        stream->putch(stream, *s);
    if (flags & FMT_FLAG_LEFT_JUSTIFY)
        for (size_t i = len; i < width; i++)
            stream->putch(stream, ' ');
}

static
void print_char(struct stream *stream, uint32_t flags, uint32_t width, char c) {
    size_t len = 1u;
    if (!(flags & FMT_FLAG_LEFT_JUSTIFY))
        for (size_t i = len; i < width; i++)
            stream->putch(stream, ' ');
    stream->putch(stream, c);
    if (flags & FMT_FLAG_LEFT_JUSTIFY)
        for (size_t i = len; i < width; i++)
            stream->putch(stream, ' ');
}

void vwprintk(struct stream *restrict stream, const char *restrict fmt, va_list ap) {
    // %[flags][width][.precision][length]specifier
    uint32_t flags = 0u;
    uint32_t width = 0u;
    uint32_t precision = 0u;
    uint32_t length = FMT_LEN_NONE;

    if (!stream || !fmt)
        return;

    while (*fmt) {
        if (*fmt != '%') {
            stream->putch(stream, *fmt++);
            continue;
        }
        fmt++;

        flags = 0u;
        while(true) {
            switch (*fmt) {
            case '-':
                flags |= FMT_FLAG_LEFT_JUSTIFY;
                fmt++;
                continue;
            case '+':
                flags |= FMT_FLAG_FORCE_PLUS;
                fmt++;
                continue;
            case ' ':
                flags |= FMT_FLAG_SPACE;
                fmt++;
                continue;
            case '#':
                flags |= FMT_FLAG_HASH;
                fmt++;
                continue;
            case '0':
                flags |= FMT_FLAG_ZERO_PAD;
                fmt++;
                continue;
            default:
                break;
            }
            break;
        }

        width = 0u;
        if (*fmt == '*') {
            const int w = va_arg(ap, int);
            if (w < 0) {
                width = (uint32_t)(-w);
                flags |= FMT_FLAG_LEFT_JUSTIFY;
            } else {
                width = (uint32_t)w;
            }
            fmt++;
        } else {
            width = str_to_uint(&fmt);
        }

        precision = 0u;
        if (*fmt == '.') {
            fmt++;
            if (*fmt == '*') {
                const int p = va_arg(ap, int);
                if (p >= 0) {
                    precision = (uint32_t)p;
                    flags |= FMT_FLAG_PRECISION;
                }
                fmt++;
            } else {
                precision = str_to_uint(&fmt);
                flags |= FMT_FLAG_PRECISION;
            }
        }

        length = FMT_LEN_NONE;
        switch (*fmt) {
        case 'h':
            length = FMT_LEN_H;
            fmt++;
            if (*fmt == 'h') {
                length = FMT_LEN_HH;
                fmt++;
            }
            break;
        case 'l':
            length = FMT_LEN_L;
            fmt++;
            if (*fmt == 'l') {
                length = FMT_LEN_LL;
                fmt++;
            }
            break;
        case 'j':
            length = FMT_LEN_J;
            fmt++;
            break;
        case 'z':
            length = FMT_LEN_Z;
            fmt++;
            break;
        case 't':
            length = FMT_LEN_T;
            fmt++;
            break;
        default:
            break;
        }

        uint64_t unum = 0u;
        int64_t inum = 0u;
        uint8_t base = 10u;
        bool is_upper = false;
        switch (*fmt) {
        case 'd':
        case 'i':
            base = 10u;
            switch (length) {
            case FMT_LEN_L:
                inum = (int64_t)va_arg(ap, long int);
                break;
            case FMT_LEN_LL:
                inum = (int64_t)va_arg(ap, long long int);
                break;
            case FMT_LEN_J:
                inum = (int64_t)va_arg(ap, intmax_t);
                break;
            case FMT_LEN_Z:
                inum = (int64_t)va_arg(ap, size_t);
                break;
            case FMT_LEN_T:
                inum = (int64_t)va_arg(ap, ptrdiff_t);
                break;
            default:
                inum = (int64_t)va_arg(ap, int);
                break;
            }
            print_signed_number(stream, flags, width, precision, inum, base, is_upper);
            goto common_specifier;
        case 'u':
            base = 10u;
            goto common_unsigned_num;
        case 'o':
            base = 8u;
            goto common_unsigned_num;
        case 'X':
            is_upper = true;
            __attribute__((fallthrough));
        case 'x':
            base = 16u;
            goto common_unsigned_num;
        case 'B':
            is_upper = true;
            __attribute__((fallthrough));
        case 'b':
            base = 8u;
        common_unsigned_num:
            switch (length) {
            case FMT_LEN_L:
                unum = (uint64_t)va_arg(ap, unsigned long int);
                break;
            case FMT_LEN_LL:
                unum = (uint64_t)va_arg(ap, unsigned long long int);
                break;
            case FMT_LEN_J:
                unum = (uint64_t)va_arg(ap, uintmax_t);
                break;
            case FMT_LEN_Z:
                unum = (uint64_t)va_arg(ap, size_t);
                break;
            case FMT_LEN_T:
                unum = (uint64_t)va_arg(ap, ptrdiff_t);
                break;
            default:
                unum = (uint64_t)va_arg(ap, unsigned int);
                break;
            }
            print_unsigned_number(stream, flags, width, precision, unum, base, is_upper);
            goto common_specifier;
        case 'c':
            print_char(stream, flags, width, (char)va_arg(ap, int));
            goto common_specifier;
        case 's': {
            print_string(stream, flags, width, precision, va_arg(ap, char *));
            goto common_specifier;
        }
        case 'p':
            flags |= FMT_FLAG_HASH;
            unum = (uint64_t)va_arg(ap, uintptr_t);
            if (!unum) {
                for (size_t i = 0; i < NULL_STR_LEN; i++)
                    stream->putch(stream, NULL_STR[i]);
                goto common_specifier;
            }
            print_unsigned_number(stream, flags, width, precision, unum, 16, false);
            goto common_specifier;
        case '%' :
            stream->putch(stream, '%');
            goto common_specifier;
        default:
            stream->putch(stream, *fmt);
        common_specifier:
            fmt++;
            break;
        }

    }
    stream->flush(stream, 0);
}

//

static
int serial_putch(struct stream *st, char c) {
    if (!st->cap || !st->buf || st->used >= st->cap || c == '\n')
        return st->flush(st, c);
    st->buf[st->used] = c;
    st->used++;
    return 0;
}

static
int serial_flush(struct stream *st, char c) {
    const char *restrict s = st->buf;
    if (s) {
        for (; *s && st->used; st->used--, s++)
            putchar(*s);
    }
    putchar(c);
    return 0;
}

static
void vprintk(const char *restrict fmt, va_list ap) {
    struct stream serial_stream = {
        .flush = &serial_flush,
        .putch = &serial_putch,
    };
    vwprintk(&serial_stream, fmt, ap);
}

//

static
int buf_putch(struct stream *st, char c) {
    if (!st->cap || !st->buf || st->used >= st->cap)
        return -1;
    st->buf[st->used] = c;
    st->used++;
    return 0;
}

static
int buf_flush(struct stream *st, char c) {
    (void) st;
    (void) c;
    return -1;
}

void vbprintk(char *restrict buf, size_t size, const char *restrict fmt, va_list ap) {
    struct stream buf_stream = {
        .buf = buf,
        .cap = size,
        .flush = &buf_flush,
        .putch = &buf_putch,
    };
    vwprintk(&buf_stream, fmt, ap);
}

//

__attribute__((format(printf, 1, 2)))
void printk(const char *restrict fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintk(fmt, ap);
    va_end(ap);
}

__attribute__((format(printf, 2, 3)))
void wprintk(struct stream *restrict stream, const char *restrict fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vwprintk(stream, fmt, ap);
    va_end(ap);
}

__attribute__((format(printf, 3, 4)))
void bprintk(char *restrict buf, size_t size, const char *restrict fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vbprintk(buf, size, fmt, ap);
    va_end(ap);
}
