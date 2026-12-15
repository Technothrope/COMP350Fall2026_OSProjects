#compile.sh for TC Connors COMP350 Fall 2026
dd if=/dev/zero of=diskc.img bs=512 count=1000
dd if=bootload of=diskc.img bs=512 count=1 conv=notrunc
as86 kernel.asm -o kernel_asm.o
bcc -ansi -c -o kernel_c.o kernel.c
ld86 -o kernel -d kernel_c.o kernel_asm.o
./loadFile kernel
./loadFile message.txt
as86 -o userlib.o userlib.asm
bcc -ansi -c -o tstpr1.o tstpr1.c
ld86 -d -o tstpr1 tstpr1.o userlib.o
./loadFile tstpr1
bcc -ansi -c -o tstpr2.o tstpr2.c
ld86 -d -o tstpr2 tstpr2.o userlib.o
./loadFile tstpr2
bcc -ansi -c -o shell.o shell.c
ld86 -d -o shell shell.o userlib.o
./loadFile shell
