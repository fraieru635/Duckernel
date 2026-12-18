CC  = gcc
AS  = nasm
LD  = ld

KERNEL_SECTORS = 64   # must match "mov dh, 16" in boot.asm

CFLAGS  = -m32 -ffreestanding -fno-pic -fno-pie -nostdlib \
          -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables \
          -Wall -Wextra -g -I. -Ikernel/Include
LDFLAGS = -m elf_i386 -T linker.ld

# Finds .c and .asm files in root and up to 3 levels of subfolders
C_SRCS   = $(wildcard *.c */*.c */*/*.c */*/*/*.c)
ASM_ALL  = $(wildcard *.asm */*.asm */*/*.asm)
ASM_SRCS = $(filter-out boot.asm kernel_entry.asm,$(ASM_ALL))
OBJS     = kernel_entry.o $(ASM_SRCS:.asm=.o) $(C_SRCS:.c=.o)

IMAGE = duckernel.img

all: $(IMAGE)

boot.bin: boot.asm
	$(AS) -f bin $< -o $@

%.o: %.asm
	$(AS) -f elf32 -g -F dwarf $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

kernel.bin: linker.ld $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $(OBJS) --oformat binary

kernel.elf: linker.ld $(OBJS)
	$(LD) -m elf_i386 -T linker.ld -o $@ $(OBJS) --oformat elf32-i386

run: $(IMAGE)
	qemu-system-i386 -drive format=raw,file=$(IMAGE)

debug: $(IMAGE)
	qemu-system-i386 -drive format=raw,file=$(IMAGE) -s -S -no-reboot -no-shutdown -d int,cpu_reset -D qemu.log

gdb: kernel.elf
	gdb -ex "target remote localhost:1234" -ex "symbol-file kernel.elf" -ex "break kernel_main" -ex "continue"

clean:
	rm -f *.bin *.img *.elf qemu.log
	find . -name "*.o" -delete

# 1. Run 'make format' ONCE (or whenever you want a fresh, clean 64MB disk)
.ONESHELL:
format: boot.bin kernel.bin
	dd if=/dev/zero of=$(IMAGE) bs=1M count=64
	echo "start=2048, type=c, bootable" | sfdisk $(IMAGE)
	mformat -i $(IMAGE)@@1M -F ::
	dd if=boot.bin of=$(IMAGE) bs=1 count=446 conv=notrunc
	dd if=kernel.bin of=$(IMAGE) bs=512 seek=1 conv=notrunc
	@if [ -d "disk_root" ]; then \
		mcopy -i $(IMAGE)@@1M -s disk_root/* ::/ ; \
	fi
	mmd -i $(IMAGE)@@1M ::/bin ::/etc ::/home ::/home/ROOT ::/tmp
	printf "" | mcopy -i $(IMAGE)@@1M - ::/tmp/blank.txt
	cat <<- 'EOF' | mcopy -i $(IMAGE)@@1M - ::/etc/sys.conf
	hostname:duckernel
	pretty_name:duckernel LTS 0.1
	codename:duckernel 0.1
	prompt:==>
	start_dir:home
	EOF
	cat <<- 'EOF' | mcopy -i $(IMAGE)@@1M - ::/etc/users.txt
	root:root:0:/home/ROOT
	EOF



# 2. Normal 'make' or 'make run' updates boot.bin & kernel.bin IN-PLACE without erasing FAT32
$(IMAGE): boot.bin kernel.bin
	@size=$$(stat -c %s kernel.bin); max=$$(( $(KERNEL_SECTORS) * 512 )); \
	if [ $$size -gt $$max ]; then \
	  echo "ERROR: kernel.bin is $$size bytes, boot.asm only loads $$max"; exit 1; fi
	@if [ ! -f "$(IMAGE)" ]; then \
	  $(MAKE) format; \
	else \
	  dd if=boot.bin of=$(IMAGE) bs=1 count=446 conv=notrunc; \
	  dd if=kernel.bin of=$(IMAGE) bs=512 seek=1 conv=notrunc; \
	fi

.PHONY: all run debug gdb clean format
