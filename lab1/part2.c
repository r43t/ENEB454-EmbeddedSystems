#include <stdio.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <time.h>
#include <sys/mman.h>
#include "address_map_arm.h"

/* Prototypes for functions used to access physical memory addresses */
int open_physical (int);
void * map_physical (int, unsigned int, unsigned int);
void close_physical (int);
int unmap_physical (void *, unsigned int);

void shift_pattern(unsigned int *);

unsigned LED_pattern;								// initial LED pattern

// TODO 1: Initialize any global variables and/or constants if desired

// END TODO 1 - Global Variables / Constants

// used to exit the program cleanly
volatile sig_atomic_t stop;
void catchSIGINT(int);
/* 
 * This program displays a sweeping red light on LEDR, which moves left and right
*/

int main(void)
{
	volatile unsigned int * LEDR_ptr;	// virtual pointer to LEDs
	int fd = -1;				// used to open /dev/mem for access to physical addresses
	void *LW_virtual;			// used to map physical addresses for the light-weight bridge
	struct timespec ts;
	time_t start_time, elapsed_time;

	// catch SIGINT from ctrl+c, instead of having it abruptly close this program
   signal(SIGINT, catchSIGINT);
	start_time = time (NULL);

	// Create access to the FPGA light-weight bridge
	if ((fd = open_physical (fd)) == -1)
		return (-1);
	else if ((LW_virtual = map_physical (fd, LW_BRIDGE_BASE, LW_BRIDGE_SPAN)) == NULL)
		return (-1);

	// Set virtual address pointers to the I/O ports
	LEDR_ptr = (unsigned int *) (LW_virtual + LEDR_BASE);

	// TODO 2: Any initialization for timers and/or LEDs goes here
	ts.tv_sec = 0;					// initial timer start
	ts.tv_nsec = 100000000L;	// Timer in nanoseconds
	unsigned int count = 0x1;		// initial count = 1 (rightmost LED)
	unsigned int i, direction = 1;	// 1 = right-to-left, -1 = left-to-right
	// END TODO 2

	// TODO 3: Write the logic for your program. While it is running, you want to shift the LED
	// pattern from right to left, then left to right, with only one LED turned on at any given moment.
	// HINT: You can use the nanosleep function to add a delay.
	// HINT2: You can abstract the changing of the LED with the shift_pattern function signature provided,
	// but you'll have to write that function
	while (!stop) 
	{
		*LEDR_ptr = count;			// update LEDR ptr to new count after each iteration
		nanosleep(&ts, NULL);		// delay in between LED changes 
		// updating count based on direction variable
		if (direction == 1) {		// moving right-to-left
			count <<= 1;				// shift left
			if (count > 0x200) {		// if leftmost LED is reached...
				count = 0x100;			// reset count to rightmost LED
				direction = -1;		// direction = left-to-rght
			}
		} else {							// moving left-to-right
			count >>= 1;				// shift right
			if (count == 0) {			// if rightmost LED  is reached...
				count = 0x1;			// reset count to leftmost LED
				direction = 1;			// direction = right-to-left
			}
		}
	}
	// END TODO 3
	
	// TODO 5: Add the behavior that you want when the program is no longer running 
	*LEDR_ptr = 0;
	printf("\nProgram Terminated.\n");
	// END TODO 5
	unmap_physical (LW_virtual, LW_BRIDGE_SPAN);	// release the physical-memory mapping
	close_physical (fd);	// close /dev/mem
	return 0;
}

/* Function to allow clean exit of the program */
void catchSIGINT(int signum)
{
	stop = 1;
}

/* shifts the pattern displayed on the LEDs */
void shift_pattern(unsigned *LED_pattern)
{
	// TODO 4 - Write the contents of the function for shifting the LED pattern
	
	// END TODO 4
}

// Open /dev/mem, if not already done, to give access to physical addresses
int open_physical (int fd)
{
	if (fd == -1)
		if ((fd = open( "/dev/mem", (O_RDWR | O_SYNC))) == -1)
		{
			printf ("ERROR: could not open \"/dev/mem\"...\n");
			return (-1);
		}
	return fd;
}

// Close /dev/mem to give access to physical addresses
void close_physical (int fd)
{
	close (fd);
}

/*
 * Establish a virtual address mapping for the physical addresses starting at base, and
 * extending by span bytes.
 */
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

/*
 * Close the previously-opened virtual address mapping
 */
int unmap_physical(void * virtual_base, unsigned int span)
{
	if (munmap (virtual_base, span) != 0)
	{
		printf ("ERROR: munmap() failed...\n");
		return (-1);
	}
	return 0;
}
