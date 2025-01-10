CROSS ?= aarch64-linux-gnu-
CC := $(CROSS)gcc

INCLUDES := -Iinclude
CFLAGS := -ffreestanding -nostdlib -mgeneral-regs-only -fno-stack-protector \
          -fno-pic -fno-pie -fno-unwind-tables -fno-asynchronous-unwind-tables \
          -Wall -Wextra -O2 -ffunction-sections -fdata-sections $(INCLUDES)
LDFLAGS := -nostdlib -static -no-pie -Wl,-T,link.ld -Wl,--build-id=none \
           -Wl,--gc-sections -Wl,-z,max-page-size=4096

C_SRCS := $(shell find hypervisor host guest -name '*.c')
S_SRCS := $(shell find hypervisor host guest -name '*.S')
OBJS := $(patsubst %.c,build/%.o,$(C_SRCS)) $(patsubst %.S,build/%.o,$(S_SRCS))

all: build/pklite.elf

build/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

build/%.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

build/pklite.elf: $(OBJS) link.ld
	$(CC) $(OBJS) $(LDFLAGS) -o $@
	@$(CROSS)size $@

tools:
	$(MAKE) -C tools

test:
	bash scripts/test.sh

run:
	bash scripts/run-qemu.sh

clean:
	rm -rf build out
	$(MAKE) -C tools clean
	$(MAKE) -f Makefile.hosttest clean

.PHONY: all tools test run clean
