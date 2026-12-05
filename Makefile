CFLAGS = -m32 -ffreestanding -fno-pic -fno-pie -fno-stack-protector -fno-builtin \
         -fno-asynchronous-unwind-tables -mno-sse -mno-mmx -O1 -Wall -Wextra \
         -fno-tree-loop-distribute-patterns -mpreferred-stack-boundary=2

all: pustakaos.elf

boot.o: boot.S
	gcc -m32 -c boot.S -o boot.o

kernel.o: kernel.c
	gcc $(CFLAGS) -c kernel.c -o kernel.o

pustakaos.elf: boot.o kernel.o linker.ld
	ld -m elf_i386 -T linker.ld -z noexecstack -o pustakaos.elf boot.o kernel.o

run: pustakaos.elf
	qemu-system-i386 -kernel pustakaos.elf -nographic -m 32M

clean:
	rm -f *.o pustakaos.elf
