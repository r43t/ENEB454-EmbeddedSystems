#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <asm/io.h>
#include "address_map_arm.h"
#include "interrupt_ID.h"

/* This is a kernel module that uses interrupts from the KEY port. The interrupt service 
 * routine increments a value. The LSB is displayed as a BCD digit on the display HEX0, 
 * and the value is also displayed as a binary number on the red lights LEDR. */
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Altera University Program");
MODULE_DESCRIPTION("DE1-SoC Computer Pushbutton Interrupt Handler");

// 7-seg bit patterns for digits 0-9
char seg7[10] =   {0b00111111, 0b00000110, 0b01011011, 0b01001111, 0b01100110, 
                   0b01101101, 0b01111101, 0b00000111, 0b01111111, 0b01100111};

void *LW_virtual;             // used to map physical addresses for the light-weight bridge

volatile int *LEDR_ptr;       // virtual address for the LEDR port
volatile int *KEY_ptr;        // virtual address for the KEY port
// TODO 1: Declare a virtual pointer to the HEX displays named HEX3_HEX0_ptr
volatile int *HEX3_HEX0_ptr;
// END TODO 1
static int value = 0;
irq_handler_t irq_handler(int irq, void *dev_id, struct pt_regs *regs)
{
   //int value = 0;  // not needed causing the HEX to jump from 0 to 3
   // Increment the value on the LEDs
   //value = *LEDR_ptr;    // not needed
   //++value;              // not needed
   if ((value & 0xFF) >= 9) {   // checks if '1000001001' is reached = 9
      value = 0;           // sets value back to '1000000000' = 0
   } else {
      value++;             // increments
   }

   *LEDR_ptr = value;      // sets LEDs to updated value

	printk(KERN_INFO "Interrupt called\n");

   // TODO 2: Set the value of the LEDR. This is a value between 0-9 and the last bit always on.
   *LEDR_ptr = (value & 0xFF) | 0x200;    // Leftmost LED is always on when value is set on LEDs
   // END TODO 2

   // TODO 3: Display the least significant digit (0-9) of the value in the 7-segment display,
   // Hint: make use of the seg7 variable 
   int least_sig_digit = value % 10;
   *HEX3_HEX0_ptr = seg7[least_sig_digit];
   // END TODO 3

   // Clear the edgecapture register (clears current interrupt)
   *(KEY_ptr + 3) = 0xF; 
   
   return (irq_handler_t) IRQ_HANDLED;
}

static int __init intitialize_pushbutton_handler(void)
{
   // generate a virtual address for the FPGA lightweight bridge
   LW_virtual = ioremap_nocache (LW_BRIDGE_BASE, LW_BRIDGE_SPAN);

   LEDR_ptr = LW_virtual + LEDR_BASE;   // init virtual address for LEDR port
   *LEDR_ptr = 0x200;                   // turn on the leftmost light

   KEY_ptr = LW_virtual + KEY_BASE;     // init virtual address for KEY port
   // Clear the PIO edgecapture register (clear any pending interrupt)
   *(KEY_ptr + 3) = 0xF; 
   // Enable IRQ generation for the 4 buttons
   *(KEY_ptr + 2) = 0xF; 

   // TODO 4: Set the HEX3_HEX0_ptr to the appropriate virtual address, and initialize the display to 0.
   // HINT: This is similar to how we set all other virtual addresses. Look in the address_map_arm.h file.
   HEX3_HEX0_ptr = LW_virtual + HEX3_HEX0_BASE; // map the HEX physical address
   *HEX3_HEX0_ptr = seg7[0];     // initialize HEX display to 0
   // END TODO 4

   // register the interrupt handler, and then return
   return request_irq (KEY_IRQ, (irq_handler_t) irq_handler, IRQF_SHARED,
      "pushbutton_irq_handler", (void *) (irq_handler));
}

static void __exit cleanup_pushbutton_handler(void)
{
   // TODO 5: Turn off the LEDs and the HEX display
   *LEDR_ptr = 0x0;        // Turn off the LEDs
   *HEX3_HEX0_ptr = 0x0;   // Turn off HEX displays
   // END TODO 5
   iounmap (LW_virtual);
   free_irq (KEY_IRQ, (void*) irq_handler); // De-register irq handler
}

module_init (intitialize_pushbutton_handler);
module_exit (cleanup_pushbutton_handler);
