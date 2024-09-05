#include <stdio.h>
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
	int fd = -1;				// used to open /dev/mem for access to physical addresses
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
		for (i = 0;i < length;i++) 
		{
			message[i]
		}
		/* display scrolling message */
		// TODO 2: Change the lines below to properly show the message
		
		// HINT 1: Try different segment values at different parts of
		// the pointers to understand which segment is where in memory.
		
		// HINT 2: Take advantage of the display_char functiont to map
		// ascii characters to their 7-segment code display equivalent.
		while (*pmessage != NULL)
		{
			*HEX5_HEX4_ptr =  display_char(*pmessage);
			*HEX5_HEX4_ptr |= display_char(*pmessage);
			*HEX3_HEX0_ptr =  display_char(*pmessage);
			*HEX3_HEX0_ptr |= display_char(*pmessage);
			*HEX3_HEX0_ptr |= display_char(*pmessage);
			*HEX3_HEX0_ptr |= display_char(*pmessage);
		}
		// END TODO 2

		// TODO 3: Make sure the message wraps around
		// check when message has "wrapped around"

		if ()			// check when message has "wrapped around"
			//...
		else
			//...

		// END TODO 3

		// TODO 4: Make sure to handle the reset button
		// HINT: Don't forget to clear the key after
		// check for KEY press

		// END TODO 4

		/* wait for timer */
		nanosleep (&ts, NULL);
		if (time (NULL) - start_time > 12) stop = 1;
	}

	// TODO 5: Clear the display 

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
		case 'i': seg7_code = 0b0000010000;
		case 'n': seg7_code = 0b0001010100;
		case 't': seg7_code = 0b0001111000;
		case 'e': seg7_code = 0b0001111100;
		case 'l': seg7_code = 0b0000111000;
		case 'S': seg7_code = 0b0001101101;
		case 'o': seg7_code = 0b0001011100;
		case 'C': seg7_code = 0b0000111001;
		case 'F': seg7_code = 0b0001110001;
		case 'P': seg7_code = 0b0001110011;
		case 'G': seg7_code = 0b0001111101;
		case 'A': seg7_code = 0b0001110111;
		case ' ': seg7_code = 0b0000000000;	
		default: seg7_code = 0b0011111111;
	}
	// END TODO 6
	return seg7_code;
}
