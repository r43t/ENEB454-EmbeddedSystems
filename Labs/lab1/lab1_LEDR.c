#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include "../address_map_arm.h"

/* Prototypes for functions used to access physical memory addresses */
int open_physical (int);
void * map_physical (int, unsigned int, unsigned int);
void close_physical (int);
int unmap_physical (void *, unsigned int);

/* This program increments the contents of the red LED parallel port */
int main(void)
{
	volatile int * LEDR_ptr; // virtual address pointer to red LEDs
	int fd = -1; // used to open /dev/mem
	void *LW_virtual; // physical addresses for light-weight bridge

	// Create virtual memory access to the FPGA light-weight bridge
	if ((fd = open_physical (fd)) == -1)
	return (-1);
	if (!(LW_virtual = map_physical (fd, LW_BRIDGE_BASE, LW_BRIDGE_SPAN)))
	return (-1);

	// Set virtual address pointer to I/O port
	LEDR_ptr = (int *) (LW_virtual + LEDR_BASE);
	unsigned int current_value = *LEDR_ptr;
	while(1)
	{
		if (current_value == 0) {
			current_value = 0x1;
			*LEDR_ptr = current_value;
		} else if (current_value & 0x200) {
			for(int i = 0;i < 10;i++) {
				current_value >>= 1;
				*LEDR_ptr = current_value;
				usleep(100000);
			}
		} else {
			current_value <<= 1;
			*LEDR_ptr = current_value;
			usleep(100000);
		}
	}
	unmap_physical (LW_virtual, LW_BRIDGE_SPAN);
	close_physical (fd);
	return 0;
}
/* Open /dev/mem to give access to physical addresses */
int open_physical (int fd)
{
	if (fd == -1) // check if already open
		if ((fd = open( "/dev/mem", (O_RDWR | O_SYNC))) == -1)
		{
			printf ("ERROR: could not open \"/dev/mem\"...\n");
			return (-1);
		}
	return fd;
}
/* Close /dev/mem to give access to physical addresses */
void close_physical (int fd)
{
	close (fd);
}
/* Establish a virtual address mapping for the physical addresses starting
* at base and extending by span bytes */
void* map_physical(int fd, unsigned int base, unsigned int span)
{
	void *virtual_base;
	// Get a mapping from physical addresses to virtual addresses
	virtual_base = mmap (NULL, span, (PROT_READ | PROT_WRITE), MAP_SHARED, fd, base);
	if (virtual_base == MAP_FAILED)
	{
		printf ("ERROR: mmap() failed...\n");
		close (fd);
		return (NULL);
	}
	return virtual_base;
}
/* Close the previously-opened virtual address mapping */
int unmap_physical(void * virtual_base, unsigned int span)
{
	if (munmap (virtual_base, span) != 0)
	{
		printf ("ERROR: munmap() failed...\n");
		return (-1);
	}
	return 0;
}
