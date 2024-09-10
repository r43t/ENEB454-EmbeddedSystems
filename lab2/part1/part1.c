#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <time.h>
#include <sys/mman.h>
#include "physical.h"
#include "address_map_arm.h"

// TODO 1: Add the message you'd like to display here
// NOTE: Make sure the message can wrap around
char message[] = "intel SoC FPGA"; 
// END TODO 1

// used to exit the program cleanly
volatile sig_atomic_t stop;
void catchSIGINT(int);
char display_char(char);

/* Program that scrolls the message intEL SoC FPGA across the 7-segment displays */
int main(void)
{
	char *pmessage;
	volatile unsigned int * HEX3_HEX0_ptr;
	volatile unsigned int * HEX5_HEX4_ptr;
	volatile unsigned int * KEY_ptr;
	int length, fd = -1;				// used to open /dev/mem for access to physical addresses
	void *LW_virtual;			// used to map physical addresses for the light-weight bridge
	struct timespec ts;
	time_t start_time;
	int scroll;					// used to pause/run scrolling

	// catch SIGINT from ^C, instead of having it abruptly close this program
   signal(SIGINT, catchSIGINT);
	start_time = time (NULL);

	// Create access to the FPGA light-weight bridge
	if ((fd = open_physical (fd)) == -1)
		return (-1);
	else if ((LW_virtual = map_physical (fd, LW_BRIDGE_BASE, LW_BRIDGE_SPAN)) == NULL)
		return (-1);

	// Set virtual address pointers to the I/O ports
	HEX3_HEX0_ptr = (unsigned int *) (LW_virtual + HEX3_HEX0_BASE);
	HEX5_HEX4_ptr = (unsigned int *) (LW_virtual + HEX5_HEX4_BASE);
	KEY_ptr = (unsigned int *) (LW_virtual + KEY_BASE);

	*HEX3_HEX0_ptr = 0;								// clear the display
	*HEX5_HEX4_ptr = 0;								// clear the display

	pmessage = message;								// point to start of message
	ts.tv_sec = 0;										// used to delay
	ts.tv_nsec = 300000000;							// 3 x 10^8 ns = 0.3 sec
	scroll = 1;
	length = strlen(message);
	int i;
	while (!stop)						
	{
		/* display scrolling message */
		// TODO 2: Change the lines below to properly show the message
		// TODO 2: Change the lines below to properly show the message

		for (i = 0; i < 6; i++) {
    		int index = (pmessage - message + i) % length;

    		if (i < 2) {
        		// Display first two characters in HEX5_HEX4
        		*HEX5_HEX4_ptr &= ~(0xFF << (8 * (1 - i)));  // Clear the current display position
        		*HEX5_HEX4_ptr |= display_char(message[index]) << (8 * (1 - i));  // Display the character
    		} else {
        		// Display next four characters in HEX3_HEX0
        		*HEX3_HEX0_ptr &= ~(0xFF << (8 * (5 - i)));  // Clear the current display position
        		*HEX3_HEX0_ptr |= display_char(message[index]) << (8 * (5 - i));  // Display the character
    		}
		}

		// END TODO 2

		// TODO 3: Make sure the message wraps around
		// check when message has "wrapped around"

		if (pmessage - message >= length - 1) {		// check when message has "wrapped around"
			pmessage = message;
		} else {
			pmessage++;
		}
		// END TODO 3

		// TODO 4: Make sure to handle the reset button
		// HINT: Don't forget to clear the key after
		// check for KEY press
		if ((*KEY_ptr & 0x1) != 0) {  // check if KEY0 (reset) is pressed
    		pmessage = message;       // reset the scrolling to the start
    		*KEY_ptr = 0xF;           // clear the key press
		}
		// END TODO 4

		/* wait for timer */
		nanosleep (&ts, NULL);
		
		if (time (NULL) - start_time > 12) { 
			stop = 1;		// stops loop after 12 seconds
		}
	}

	// TODO 5: Clear the display 
	*HEX3_HEX0_ptr = 0;	// clear hex3-hex0 displays
	*HEX5_HEX4_ptr = 0;	// clear hex5-hex4 displays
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

char display_char(char c)
{
	// TODO 6: Here's where you can implement the mapping from
	// character to 7-segment display code.
	char seg7_code;
	switch (c)
	{
		case ' ': seg7_code = 0b00000000; break;
		case 'i': seg7_code = 0b00000100; break;
		case 'n': seg7_code = 0b01010100; break;
		case 't': seg7_code = 0b01111000; break;
		case 'e': seg7_code = 0b01111001; break;
		case 'l': seg7_code = 0b00111000; break;
		case 'S': seg7_code = 0b01101101; break;
		case 'o': seg7_code = 0b01011100; break;
		case 'C': seg7_code = 0b00111001; break;
		case 'F': seg7_code = 0b01110001; break;
		case 'P': seg7_code = 0b01110011; break;
		case 'G': seg7_code = 0b01111101; break;
		case 'A': seg7_code = 0b01110111; break;	
		default: seg7_code = 0b011111111; break;
	}
	// END TODO 6
	return seg7_code;
}
