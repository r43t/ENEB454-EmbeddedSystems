# This makefile will allow you to make a kernel mod like you did in lab 1
# HINT: The contents of the Makefile should be almost identical to the one
# in lab 1, but you're generating stopwatch.o instead.
obj-m += stopwatch.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean

