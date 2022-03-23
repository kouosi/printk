all: test.c printf.c
	cc -Wall -Wextra test.c -o $@

asan: test.c printf.c
	cc -Wall -Wextra test.c -o $@ -fsanitize=address
