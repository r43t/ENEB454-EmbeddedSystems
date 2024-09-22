#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <asm/io.h>
#include "address_map_arm.h"
#include "interrupt_ID.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Intel FPGA University Program");
MODULE_DESCRIPTION("Embedded Linux Exercise");

/* Kernel device driver that implements a real-time stopwatch on the HEX displays. The
 * stopwatch is decremented from an initial value to 0 by timer interrupts at 1/100 second
 * intervals. The stopwatch can be stopped/started by pressing pushbutton KEY0. The KEY
 * port is also supported using an interrupt. When the stopwatch is stopped, it can be
 * set to a starting time by using KEY1, KEY2, and KEY3. Pressing KEY1 causes the
 * hundredth to be set using the SW switches, pressing KEY2 sets the seconds, and pressing
 * KEY3 sets the minutes. The maximum values possible are 59 for minutes, 59 for seconds,
 * and 99 for hundredths. */
void *LW_virtual;             // used to map physical addresses for the light-weight bridge
volatile int * timer0_ptr;		// virtual pointer to FPGA timer
volatile int * KEY_ptr; 		// virtual pointer to KEY pushbutton port
volatile int * SW_ptr; 			// virtual pointer to SW switch port
volatile int * HEX3_HEX0_ptr; // virtual pointer to HEX displays
volatile int * HEX5_HEX4_ptr; // virtual pointer to HEX displays
int time = 0;						// stopwatch time
int runtime = 1;					// stopwatch control


// TODO 1: Set the digits 0-9 in the seg7 array
char seg7[10] =	{0b00111111,	// 0
						0b00000110,		// 1
						0b01011011,		// 2
						0b01001111,		// 3
						0b01100110,		// 4
						0b01101101,		// 5
						0b01111101,		// 6
						0b00000111,		// 7
						0b01111111,		// 8
						0b01100111};	// 9
// END TODO 1

/* The KEY port interrupt handler. */
irq_handler_t irq_handler_KEY(int irq, void *dev_id, struct pt_regs *regs)
{
	int edgecapture, switches, MM, SS, DD;

	edgecapture = *(KEY_ptr + 0x3);						// read Edgecapture register
	*(KEY_ptr + 0x3) = edgecapture;						// clear Edgecapture bits
	
	switches = *SW_ptr;										// used to set the stopwatch
	// extract minutes, seconds, and hundredths from the current time
	MM = time / 6000;			// MM = minutes (time is in hundredths of a second)
	DD = time % 6000;			// DD = seconds x 100
	SS = DD / 100;				// SS = seconds
	DD = DD % 100;				// DD = hundredths of a second


	// TODO 2: Calculate the appropriate for each segment
	// when the relevant button is pressed
	// HINT: The value in switches will be useful to do this.

	// If Key0 is pressed, toggle the stopwatch
	if (edgecapture & 0x1) {
		runtime ^= 1;
	} else if (edgecapture & 0x2) {
		DD = switches % 100;
	} else if (edgecapture & 0x4) {
		SS = switches % 60;
	} else {
		MM = switches % 60;
	}

	// END TODO 2

	// TODO 3: Compute the current time
	// Hint: It should be in 100th of a second
	time = (MM * 6000) + (SS * 100) + DD;

	// END TODO 3

   return (irq_handler_t) IRQ_HANDLED;
}
/* The FPGA timer interrupt handler. It decrements the time and then displays it */
irq_handler_t irq_handler_timer(int irq, void *dev_id, struct pt_regs *regs)
{
	int hundredths, min, sec;
	int MM, SS, DD; // Declaring MM, SS, and DD 
   // Clear the timer control register (clears current interrupt)
	*(timer0_ptr) = 0; 										// clear the interrupt
   
	if (time != 0 && runtime)	// stop when time reaches 0, and stop if runtime = 0
		time -= 1;

	// TODO 4: Set the appropriate 7-segment displays to reflect the
	// current time in the stopwatch.
	// HINT: This should be similar to part 2 of the lab.
	
	MM = time / 6000;			// MM = minutes (time is in hundredths of a second)
	DD = time % 6000;			// DD = seconds x 100
	SS = DD / 100;				// SS = seconds
	DD = DD % 100;				// DD = hundredths of a second

	// most significant min. digit
	*HEX5_HEX4_ptr = seg7[MM / 10] << 8;

	// least significant min. digit
	*HEX5_HEX4_ptr |= seg7[MM % 10];

	// hundredths = seconds x 100
	hundredths = time % 6000; 
	sec = hundredths / 100;

	// most sig seconds digit	
	*HEX3_HEX0_ptr = seg7[SS / 10] << 24;

	// least sig seconds digit
	*HEX3_HEX0_ptr |= seg7[SS % 10] << 16;

	hundredths = hundredths % 100;

	// most sig hundredths digit
	*HEX3_HEX0_ptr |= seg7[DD / 10] << 8;

	// least sig hundredths digit
	*HEX3_HEX0_ptr |= seg7[DD % 10];

	// END TODO 4

   return (irq_handler_t) IRQ_HANDLED;
}

/* Device driver initialization function */
static int __init initialize_handlers(void)
{
	int counter, ret_val;
	
	// generate a virtual address for the FPGA lightweight bridge
	LW_virtual = ioremap_nocache (LW_BRIDGE_BASE, LW_BRIDGE_SPAN);
	KEY_ptr = LW_virtual + KEY_BASE;					// KEY pushbutton port
	SW_ptr = LW_virtual + SW_BASE;					// SW switch port
	timer0_ptr = LW_virtual + TIMER0_BASE;			// FPGA timer port

	// register the interrupt handlers
	ret_val = (int) request_irq(KEY_IRQ, (irq_handler_t) irq_handler_KEY, IRQF_SHARED, 
		"irq_handler_KEY", (void *) (irq_handler_KEY));
	ret_val = (int) request_irq (TIMER0_IRQ, (irq_handler_t) irq_handler_timer, IRQF_SHARED,
      "irq_handler_timer", (void *) (irq_handler_timer));

	// set up the KEY port
	*(KEY_ptr + 0x3) = 0xF;								// clear Edgecapture register
	*(KEY_ptr + 0x2) = 0xF;								// enable interrupts for all buttons
	
	// TODO 5: Set the initial time (59:59:99)

	time = (59*6000) + (59*100) + 99;

	// END TODO 5

	/* Set up the FPGA timer */

	/* Set the timer period */
	counter = 1000000;				// period = 1/(100 MHz) x (1 x 10^6) = 0.01 sec
	*(timer0_ptr + 0x2) = (counter & 0xFFFF);
	*(timer0_ptr + 0x3) = (counter >> 16) & 0xFFFF;

	HEX3_HEX0_ptr = LW_virtual + HEX3_HEX0_BASE;   // virtual address for HEX port
	HEX5_HEX4_ptr = LW_virtual + HEX5_HEX4_BASE;   // virtual address for HEX port
	*HEX3_HEX0_ptr = 0; 	// clear the display
	*HEX5_HEX4_ptr = 0; 	// clear the display
	
	/* Start the timer, enable its interrupts */
	*(timer0_ptr + 1) = 0x7;	// STOP = 0, START = 1, CONT = 1, ITO = 1 

	return ret_val;
}

/* Device driver exit function */
static void __exit cleanup_handlers(void)
{
	*(timer0_ptr + 1) = 0x8;		// STOP = 1, START = 0, CONT = 0, ITO = 0 
	*HEX3_HEX0_ptr = 0; 				// clear the display
	*HEX5_HEX4_ptr = 0; 				// clear the display
   iounmap (LW_virtual);
	free_irq (KEY_IRQ, (void*) irq_handler_KEY);
	free_irq (TIMER0_IRQ, (void*) irq_handler_timer);
}

module_init (initialize_handlers);
module_exit (cleanup_handlers);
