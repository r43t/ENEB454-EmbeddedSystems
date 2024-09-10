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

/* Kernel module that displays a real-time timer on the HEX displays. The time is
 * incremented by an interrupt service routine for a timer that expires every 1/100 second */

void *LW_virtual;             // used to map physical addresses for the light-weight bridge
volatile int * timer0_ptr;		// virtual pointer to FPGA timer
volatile int * HEX3_HEX0_ptr; // virtual pointer to HEX displays
volatile int * HEX5_HEX4_ptr; // virtual pointer to HEX displays
int time = 0;						// stop watch time
/* seven segment display codes for decimal digits */

// TODO 1: Set the digits 0-9 in the seg7 array
char seg7[10] = {0b00111111,  // 0
                 0b00000110,  // 1
                 0b01011011,  // 2
                 0b01001111,  // 3
                 0b01100110,  // 4
                 0b01101101,  // 5
                 0b01111101,  // 6
                 0b00000111,  // 7
                 0b01111111,  // 8
                 0b01101111}; // 9
// END TODO 1

/* The FPGA timer interrupt handler. It increments the time and then displays it */
irq_handler_t irq_handler(int irq, void *dev_id, struct pt_regs *regs)
{
	int hundredths, min, sec;
	// Clear the timer control register (clears current interrupt)
	*(timer0_ptr) = 0; 										// clear the interrupt
   
	time += 1;
	// TODO 2: Check if you have reached the max amount of time
	// and if so roll back to 0 (that is 59:59:99).
	// HINT: time is in hundredths of a second.
	if (time >= 360000) {		// 59:59:99 = 
   	time = 0;  // Reset to 0 after reaching max time (59:59.99)
	}
	// END TODO 2

	// TODO 3: Set the approriate seven segment display character
	// HINT 1: Use the seg7 array you defined above.
	// HINT 2: This should be very similar to the display in part 1.

	/* find the 7-segment display pattern */
	min = time / 6000;										// time is in hundredths of a second
	
	// most significant minute digit
	*HEX5_HEX4_ptr = seg7[min / 10] << 8;	// 0b0011111111;

	// least significant minute digit
	*HEX5_HEX4_ptr |= seg7[min % 10];		// 0b0011111111;

	// hundredths = seconds x 100
	hundredths = time % 6000;	
	sec = hundredths / 100;

	// most sig seconds digit
	*HEX3_HEX0_ptr = seg7[sec / 10] << 8;	// 0b0011111111;

	// least sig seconds digit
	*HEX3_HEX0_ptr |= seg7[sec % 10];		// 0b0011111111;

	hundredths = hundredths % 100;

	// most sig hundredths digit
	*HEX3_HEX0_ptr |= seg7[hundredths / 10] << 24; // 0b0011111111;	

	// least sig hundredths digit
	*HEX3_HEX0_ptr |= seg7[hundredths % 10] << 16; // 0b0011111111;
	
	// END TODO 3

	return (irq_handler_t) IRQ_HANDLED;
}

/* Device driver initialization function */
static int __init intitialize_timer_handler(void)
{
	int counter, ret_val;
	
	// register the interrupt handler
	ret_val = (int) request_irq (TIMER0_IRQ, (irq_handler_t) irq_handler, IRQF_SHARED,
		"irq_handler", (void *) (irq_handler));

	// generate a virtual address for the FPGA lightweight bridge
	LW_virtual = ioremap_nocache (LW_BRIDGE_BASE, LW_BRIDGE_SPAN);

	/* Set up the FPGA timer */
	timer0_ptr = LW_virtual + TIMER0_BASE;				// FPGA timer base address

	/* Set the timer period */
	counter = 1000000;				// period = 1/(100 MHz) x (1 x 10^6) = 0.01 sec
	*(timer0_ptr + 0x2) = (counter & 0xFFFF);
	*(timer0_ptr + 0x3) = (counter >> 16) & 0xFFFF;

	/* Start the timer, enable its interrupts */
	*(timer0_ptr + 1) = 0x7;	// STOP = 0, START = 1, CONT = 1, ITO = 1 

	HEX3_HEX0_ptr = LW_virtual + HEX3_HEX0_BASE;   // virtual address for HEX port
	HEX5_HEX4_ptr = LW_virtual + HEX5_HEX4_BASE;   // virtual address for HEX port
	*HEX3_HEX0_ptr = 0; 	// clear the display
	*HEX5_HEX4_ptr = 0; 	// clear the display
	
	return ret_val;
}

/* Device driver exit function */
static void __exit cleanup_timer_handler(void)
{
	/* Stop the timer */
	*(timer0_ptr + 1) = 0x8;		// STOP = 1, START = 0, CONT = 0, ITO = 0 
	*HEX3_HEX0_ptr = 0; 				// clear the display
	*HEX5_HEX4_ptr = 0; 				// clear the display
   iounmap (LW_virtual);
	free_irq (TIMER0_IRQ, (void*) irq_handler);
}

module_init (intitialize_timer_handler);
module_exit (cleanup_timer_handler);
