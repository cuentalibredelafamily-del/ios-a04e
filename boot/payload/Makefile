CROSS = aarch64-linux-gnu-
CC = $(CROSS)gcc
OBJCOPY = $(CROSS)objcopy
CFLAGS = -ffreestanding -fno-stack-protector -fno-pic -mgeneral-regs-only -O2 -march=armv8-a -Wall -Wextra
LDFLAGS = -T linker.ld -nostdlib -Wl,--build-id=none -Wl,-z,max-page-size=4096
OBJS = start.o main.o msdc.o
.RECIPEPREFIX = >

all: payload.bin

start.o: start.S
> $(CC) $(CFLAGS) -c $< -o $@

main.o: main.c
> $(CC) $(CFLAGS) -c $< -o $@

msdc.o: msdc.c msdc.h
> $(CC) $(CFLAGS) -c $< -o $@

payload.elf: $(OBJS) linker.ld
> $(CC) $(LDFLAGS) $(OBJS) -o $@

payload.bin: payload.elf
> $(OBJCOPY) -O binary $< $@

clean:
> rm -f *.o payload.elf payload.bin

.PHONY: all clean
