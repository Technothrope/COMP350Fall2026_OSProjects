#compile.sh for TC Connors COMP350 Fall 2026
dd if=/dev/zero of=diskc.img bs=512 count=1000
dd if=bootload of=diskc.img bs=512 count=1 conv=notrunc
as86 kernel.asm -o kernel_asm.o
bcc -ansi -c -o kernel_c.o kernel.c
ld86 -o kernel -d kernel_c.o kernel_asm.o
dd if=kernel of=diskc.img bs=512 conv=notrunc seek=3
# Write Step 3 test message into sector 30 after rebuilding diskc.img
dd if=message.txt of=diskc.img bs=512 count=1 seek=30 conv=notrunc

