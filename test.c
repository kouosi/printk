#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include "printf.c"

#define print(fmt,...) do { \
        printf("\033[1;44m"fmt"\033[0m\n" __VA_OPT__(,) __VA_ARGS__); \
        printk("\033[1;44m"fmt"\033[0m\n" __VA_OPT__(,) __VA_ARGS__); \
    } while(0)

void test_string(void) {
    // basic test
    print("%s", "Hello");
    print("%s", "");
    print("%s", "   ");
    print("%s", "こんにちは");
    print("%s", "😀😃😄😁");
    print("%s", NULL);

    // width test
    print("%10s", "Hello");
    print("%1s", "Hello");
    print("%*s", 8, "Yo");
    print("%*s", 2, "Hello");
    print("%10s", NULL);
    print("%.3s", NULL);

    // left align test
    print("%-10s END", "Hi");
    print("%-1s END", "Hello");
    print("%.*s", 2, NULL);
    print("%.*s", 0, NULL);
    print("%.2s", NULL);

    // precision test
    print("%.5s", "Hi");
    print("%.5s", "Hello");
    print("%.3s", "Testing");
    print("%.*s", 2, "Test");
    print("%.0s END", "ABC");
    print("%.*s", 2, "Test");
    print("%.*s", -2, NULL);
    print("%.2s", NULL);
    print("%.3s", "😀😃😄😁");

    // width and precision
    print("%-10.3s END", "Testing");
    print("%10.3s END", "Testing");
    print("%-10.0s END", "X");
    print("%-10.0s END", "1222");
    print("%*.*s", 8, 3, "ABCDEFG");
    print("%*.*s", 8, 3, NULL);
    print("%100s END", "a");
    print("%.50s", "abcdefghijklmnopqrstuvwxyz");

    // multiple
    print("%s %s", "A", "B");
    print("%10s %-10.3s %s end", "hi", "testing", "x");
    char s[] = { 'a', 'b', '\0', 'c', 'd', 0 };
    print("%s %s", s, s);

    // others
    print("%0000005s", "Hi");
    print("%-00010.3s", "testing");
    print("% s", "spaceflagignored");
    print("%+10s", "plusignored");
    print("%#10s", "sharpignored");
    print("%'10s", "apostropheignored"); // FIXME
    char long_str[1024];
    for (int i = 0; i < 1023; i++) long_str[i] = 'a' + (i % 26);
    long_str[1023] = '\0';
    print("%s", long_str);
}

void test_char(void) {
    // basic tests
    print("%c", 'A');
    print("%c", ' ');
    print("%c", '\n');
    print("%c", '\t');
    print("%c", 65);
    print("%c", 0);

    // width tests
    print("%5c", 'A');
    print("%1c", 'A');
    print("%*c", 5, 'B');
    print("%*c", 1, 'C');
    print("%10c", 0);

    // left align tests
    print("%-5cEND", 'A');
    print("%-1cEND", 'B');
    print("%-10cEND", 0);
    print("%-5cEND", '\n');

    // precision tests (precision is ignored for %c)
    print("%.5c", 'A');
    print("%.0c", 'A');
    print("%.*c", 3, 'Z');
    print("%.10c", 0);

    // width and precision (precision ignored)
    print("%10.3cEND", 'A');
    print("%-10.0cEND", 'B');
    print("%*.*c", 5, 3, 'C');
    print("%*.*c", 5, 3, 0);

    // multiple chars
    print("%c %c", 'A', 'B');
    print("%5c %-5c %c END", 'X', 'Y', 'Z');

    // tests with special flags (ignored)
    print("%0005c", 'A');
    print("%-00010c", 'B');
    print("% c", 'A');
    print("%+10c", 'C');
    print("%#10c", 'D');
    print("%'10c", 'E');

    // edge cases with integer range
    print("%c", 255);
    print("%c", -1);

    // embedded nulls in a buffer (still prints first char only)
    char buf[] = { 'a', 'b', '\0', 'x' };
    print("%c %c %c %c", buf[0], buf[1], buf[2], buf[3]);
}

void test_pointer(void) {
    int a = 42;
    int *ptr = &a;
    int *null_ptr = NULL;
    char c = 'X';
    void *void_ptr = &c;

    // basic pointer output
    print("%p", ptr);
    print("%p", &a);
    print("%p", void_ptr);
    print("%p", null_ptr);

    // width tests
    print("%20p", ptr);
    print("%1p", ptr);
    print("%*p", 20, ptr);
    print("%*p", 1, ptr);

    // left alignment
    print("%-20pEND", ptr);
    print("%-1pEND", ptr);
    print("%-20pEND", null_ptr);

    // precision tests (ignored for %p)
    print("%.5p", ptr);
    print("%.0p", ptr);
    print("%.*p", 10, ptr);

    // width + precision (precision ignored)
    print("%20.10pEND", ptr);
    print("%-20.5pEND", ptr);
    print("%*.*p", 20, 10, ptr);
    print("%*.*p", 5, 3, null_ptr);

    // multiple pointers
    print("%p %p %p", ptr, &c, null_ptr);

    // pointers to different types
    int arr[5];
    double d = 3.14;
    char *str = "Hello";
    print("%p %p %p %p", arr, &d, str, str + 2);

    // edge cases: extreme pointer values
    print("%p", (void *)0);
    print("%p", (void *)0x1);
    print("%p", (void *)0xFFFFFFFFFFFFFFFF);
    print("%p", (void *)0x7FFFFFFFFFFFFFFF);
    print("%p", (void *)0xDEADBEEF);

    // ignored flags
    print("%-20pEND", ptr);
    print("%+20pEND", ptr);
    print("% 20pEND", ptr);
    print("%#20pEND", ptr);
    print("%020pEND", ptr);

    // testing pointer arithmetic (should just print address)
    print("%p", str + 3);
    print("%p", arr + 4);
}


#include <limits.h>

void test_unsigned(void) {
    unsigned int zero = 0;
    unsigned int one = 1;
    unsigned int small = 42;
    unsigned int large = UINT_MAX; // max unsigned int
    unsigned int mid = UINT_MAX / 2;

    // basic tests
    print("%u", zero);
    print("%u", one);
    print("%u", small);
    print("%u", large);

    // width tests
    print("%10u", zero);
    print("%1u", small);
    print("%*u", 10, small);
    print("%*u", 1, large);

    // left align tests
    print("%-10uEND", small);
    print("%-1uEND", small);
    print("%-10uEND", zero);

    // zero padding
    print("%010u", small);
    print("%010u", zero);
    print("%0*u", 10, large);

    // precision tests
    print("%.5u", zero);
    print("%.5u", small);
    print("%.10u", large);
    print("%.0u", zero);          // zero precision with zero value
    print("%.0u", small);         // zero precision with non-zero value
    print("%.*u", 5, small);
    print("%.*u", 0, small);

    // width + precision
    print("%10.5u", small);
    print("%-10.5uEND", small);
    print("%*.*u", 10, 5, small);
    print("%*.*u", 5, 10, small); // precision > width

    // multiple values
    print("%u %u %u", zero, one, large);
    print("%10u %-10.5u %u END", zero, small, large);

    // edge cases: very large numbers
    print("%u", UINT_MAX);
    print("%u", UINT_MAX - 1);
    print("%u", UINT_MAX / 2);
    print("%u", UINT_MAX / 10);

    // ignored flags for unsigned
    print("%+10u", small);   // plus ignored
    print("%-+10uEND", small); // plus ignored
    print("% u", small);     // space ignored
    print("%#10u", small);   // hash ignored
    print("%'10u", small);   // apostrophe ignored, grouping

    // combination tests
    print("%0*.*u", 10, 5, small);
    print("%-0*.*uEND", 10, 5, small);
}

void test_int(void) {
    // Basic
    print("BASIC:");
    print("%d", 0);
    print("%d", 42);
    print("%d", -42);
    print("%d", 123456789);
    print("%d", -123456789);

    // Edge limits
    print("LIMITS:");
    print("%d", INT_MAX);
    print("%d", INT_MIN);

    // Width
    print("WIDTH:");
    print("|%5d|", 42);           // right padded
    print("|%5d|", -42);
    print("|%1d|", 42);
    print("|%0d|", 42);          // width=0 should be no padding
    print("|%10d|", 0);
    print("|%20d|", INT_MAX);

    // Left-align (-)
    print("LEFT ALIGN `-`:");
    print("|%-5d|", 42);
    print("|%-5d|", -42);
    print("|%-10d|", 0);

    // Zero-padding
    print("ZERO PAD `0`:");
    print("|%05d|", 42);
    print("|%05d|", -42);        // minus should come before zeroes
    print("|%010d|", 12345);
    print("|%010d|", -12345);

    // Precision
    print("PRECISION:");
    print("|%.0d|", 0);          // should print empty
    print("|%.5d|", 42);
    print("|%.5d|", -42);
    print("|%.10d|", INT_MAX);
    print("|%.10d|", INT_MIN + 1);

    // Width + precision
    print("WIDTH + PRECISION:");
    print("|%10.5d|", 42);
    print("|%10.5d|", -42);
    print("|%5.10d|", 42);
    print("|%5.10d|", -42);
    print("|%20.15d|", INT_MAX);

    // Flags: plus
    print("FLAG `+`:");
    print("|%+d|", 42);
    print("|%+d|", -42);
    print("|%+5d|", 42);
    print("|%+5d|", -42);
    print("|%+05d|", 42);        // + with zero-padding
    print("|%+05d|", -42);

    // Flags: space
    print("FLAG ` ` (space):");
    print("|% d|", 42);
    print("|% d|", -42);
    print("|% 5d|", 42);
    print("|% 5d|", -42);
    print("|% 05d|", 42);        // space + zero
    print("|% 05d|", -42);

    // Flags combinations
    print("FLAG COMBINATIONS:");
    print("|%+ d|", 42);         // + overrides space
    print("|%-+10d|", 42);
    print("|%- 10d|", 42);
    print("|%0+10d|", 42);       // zero + plus
    print("|%0 10d|", 42);       // zero + space
    print("|%-05d|", 42);        // '-' should cancel '0' flag

    // Length: hh
    signed char hh1 = 127;
    signed char hh2 = -128;
    print("LENGTH `hh`:");
    print("%hhd", hh1);
    print("%hhd", hh2);
    print("%hhd", (signed char)300);   // overflow wrap

    // Length: h
    short h1 = 32767;
    short h2 = -32768;
    print("LENGTH `h`:");
    print("%hd", h1);
    print("%hd", h2);

    // Length: l (long)
    long l1 = 2147483647L;
    long l2 = -2147483648L;
    print("LENGTH `l`:");
    print("%ld", l1);
    print("%ld", l2);

    // Length: ll (long long)
    long long ll1 = 9223372036854775807LL;
    long long ll2 = -9223372036854775807LL - 1;
    print("LENGTH `ll`:");
    print("%lld", ll1);
    print("%lld", ll2);

    // Mixed complex cases
    print("MIXED COMPLEX CASES:");
    print("|%+- 010d|", 42);
    print("|%+- 010d|", -42);
    print("|% -10.5d|", 42);
    print("|%0-10.5d|", 42);
    print("|%-+10.5d|", 42);
    print("|%+020.10d|", INT_MAX);
    print("|% 020.10d|", INT_MIN + 123);

    // Crazy edge widths & precision
    print("CRAZY WIDTH/PRECISION:");
    print("|%100d|", 12345);
    print("|%.50d|", 12345);
    print("|%100.50d|", 12345);
    print("|%100.50d|", -12345);

    // Zero + precision (zero ignored when precision defined)
    print("ZERO IGNORED WITH PRECISION:");
    print("|%010.5d|", 42);
    print("|%010.5d|", -42);

    // Negative width / precision (if your printf handles them)
    print("NEGATIVE WIDTH/PREC:");
    print("|%*d|", -10, 42);       // negative width = left align
    print("|%.*d|", -5, 42);       // negative precision = ignored or zero?
    print("|%*.*d|", -10, 5, 42);
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    // test_char();
    // test_string();
    // test_pointer();
    // test_unsigned();
    test_int();
}
