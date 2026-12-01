# Сборка под устройство: little-endian MIPS32r2, glibc.
# Нужен кросс-компилятор, например: sudo apt install gcc-mipsel-linux-gnu
CROSS ?= mipsel-linux-gnu-
CC    := $(CROSS)gcc
CFLAGS := -O2 -march=mips32 -mabi=32 -fPIC -fvisibility=hidden -fno-stack-protector -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -Wall

libemu_sh.so: sh_launcher.c
	$(CC) $(CFLAGS) -shared -o $@ $< -Wl,--hash-style=sysv
	$(CROSS)strip --strip-unneeded $@

check:
	file libemu_sh.so   # ожидаем: ELF 32-bit LSB shared object, MIPS, MIPS32

clean:
	rm -f libemu_sh.so
