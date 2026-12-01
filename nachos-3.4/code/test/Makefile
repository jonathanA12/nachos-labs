# use normal make for this Makefile
#
# Makefile for building user programs to run on top of Nachos
#
# Several things to be aware of:
#
#    Nachos assumes that the location of the program startup routine (the
# 	location the kernel jumps to when the program initially starts up)
#       is at location 0.  This means: start.o must be the first .o passed 
# 	to ld, in order for the routine "Start" to be loaded at location 0
#

# if you are cross-compiling, you need to point to the right executables
# and change the flags to ld and the build procedure for as

GCCDIR = ../../../gnu-decstation-ultrix/decstation-ultrix/2.95.3/

LDFLAGS = -T script -N
ASFLAGS = -mips2
CPPFLAGS = $(INCDIR)

# if you aren't cross-compiling:
# GCCDIR =
# LDFLAGS = -N -T 0
# ASFLAGS =
# CPPFLAGS = -P $(INCDIR)

PATH = $(GCCDIR):/lib:/usr/bin:/bin

CC = $(GCCDIR)gcc -B../../../gnu-decstation-ultrix/
AS = $(GCCDIR)as
LD = $(GCCDIR)ld

CPP = gcc -m32 -E
INCDIR =-I../userprog -I../threads
CFLAGS = -G 0 -c $(INCDIR)

all: halt shell matmult sort exit_test yield_test join_invalid_test \
	fork_test fork_multi_test fork_memory_test fork_limit_test \
	exec_test exec_target exec_invalid_test kill_test

start.o: start.s ../userprog/syscall.h
	$(CPP) $(CPPFLAGS) start.c > strt.s
	$(AS) $(ASFLAGS) -o start.o strt.s
	rm strt.s

halt.o: halt.c
	$(CC) $(CFLAGS) -c halt.c
halt: halt.o start.o
	$(LD) $(LDFLAGS) start.o halt.o -o halt.coff
	../bin/coff2noff halt.coff halt

shell.o: shell.c
	$(CC) $(CFLAGS) -c shell.c
shell: shell.o start.o
	$(LD) $(LDFLAGS) start.o shell.o -o shell.coff
	../bin/coff2noff shell.coff shell

sort.o: sort.c
	$(CC) $(CFLAGS) -c sort.c
sort: sort.o start.o
	$(LD) $(LDFLAGS) start.o sort.o -o sort.coff
	../bin/coff2noff sort.coff sort

matmult.o: matmult.c
	$(CC) $(CFLAGS) -c matmult.c
matmult: matmult.o start.o
	$(LD) $(LDFLAGS) start.o matmult.o -o matmult.coff
	../bin/coff2noff matmult.coff matmult
exit_test.o: exit_test.c
	$(CC) $(CFLAGS) -c exit_test.c

exit_test: exit_test.o start.o
	$(LD) $(LDFLAGS) start.o exit_test.o -o exit_test.coff
	../bin/coff2noff exit_test.coff exit_test
yield_test.o: yield_test.c
	$(CC) $(CFLAGS) -c yield_test.c

yield_test: yield_test.o start.o
	$(LD) $(LDFLAGS) start.o yield_test.o -o yield_test.coff
	../bin/coff2noff yield_test.coff yield_test
join_invalid_test.o: join_invalid_test.c
	$(CC) $(CFLAGS) -c join_invalid_test.c

join_invalid_test: join_invalid_test.o start.o
	$(LD) $(LDFLAGS) start.o join_invalid_test.o -o join_invalid_test.coff
	../bin/coff2noff join_invalid_test.coff join_invalid_test

fork_test.o: fork_test.c
	$(CC) $(CFLAGS) -c fork_test.c
fork_test: fork_test.o start.o
	$(LD) $(LDFLAGS) start.o fork_test.o -o fork_test.coff
	../bin/coff2noff fork_test.coff fork_test

fork_multi_test.o: fork_multi_test.c
	$(CC) $(CFLAGS) -c fork_multi_test.c
fork_multi_test: fork_multi_test.o start.o
	$(LD) $(LDFLAGS) start.o fork_multi_test.o -o fork_multi_test.coff
	../bin/coff2noff fork_multi_test.coff fork_multi_test

fork_memory_test.o: fork_memory_test.c
	$(CC) $(CFLAGS) -c fork_memory_test.c
fork_memory_test: fork_memory_test.o start.o
	$(LD) $(LDFLAGS) start.o fork_memory_test.o -o fork_memory_test.coff
	../bin/coff2noff fork_memory_test.coff fork_memory_test

fork_limit_test.o: fork_limit_test.c
	$(CC) $(CFLAGS) -c fork_limit_test.c
fork_limit_test: fork_limit_test.o start.o
	$(LD) $(LDFLAGS) start.o fork_limit_test.o -o fork_limit_test.coff
	../bin/coff2noff fork_limit_test.coff fork_limit_test

exec_test.o: exec_test.c
	$(CC) $(CFLAGS) -c exec_test.c
exec_test: exec_test.o start.o
	$(LD) $(LDFLAGS) start.o exec_test.o -o exec_test.coff
	../bin/coff2noff exec_test.coff exec_test

exec_target.o: exec_target.c
	$(CC) $(CFLAGS) -c exec_target.c
exec_target: exec_target.o start.o
	$(LD) $(LDFLAGS) start.o exec_target.o -o exec_target.coff
	../bin/coff2noff exec_target.coff exec_target

exec_invalid_test.o: exec_invalid_test.c
	$(CC) $(CFLAGS) -c exec_invalid_test.c
exec_invalid_test: exec_invalid_test.o start.o
	$(LD) $(LDFLAGS) start.o exec_invalid_test.o -o exec_invalid_test.coff
	../bin/coff2noff exec_invalid_test.coff exec_invalid_test

kill_test.o: kill_test.c
	$(CC) $(CFLAGS) -c kill_test.c
kill_test: kill_test.o start.o
	$(LD) $(LDFLAGS) start.o kill_test.o -o kill_test.coff
	../bin/coff2noff kill_test.coff kill_test
