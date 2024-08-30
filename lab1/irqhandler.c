#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <asm/io.h>
#include "address_map_arm.h"
#include "interrupt_ID.h"

void * LW_virtual; // Lightweight bridge base address
volatile int *LEDR_ptr, *KEY_ptr; // virtual addresses
irq_handler_t irq_handler(int irq, void *dev_id, struct pt_regs *regs)
{
   *LEDR_ptr = *LEDR_ptr + 1;
   // Clear the Edgecapture register (clears current interrupt)
   *(KEY_ptr + 3) = 0xF;
   return (irq_handler_t) IRQ_HANDLED;
}
static int __init initialize_pushbutton_handler(void)
{
   int value;
   // generate a virtual address for the FPGA lightweight bridge
   LW_virtual = ioremap_nocache (LW_BRIDGE_BASE, LW_BRIDGE_SPAN);
   LEDR_ptr = LW_virtual + LEDR_BASE; // virtual address for LEDR port
   *LEDR_ptr = 0x200; // turn on the leftmost light
   KEY_ptr = LW_virtual + KEY_BASE; // virtual address for KEY port
   *(KEY_ptr + 3) = 0xF; // Clear the Edgecapture register
   *(KEY_ptr + 2) = 0xF; // Enable IRQ generation for the 4 buttons
   // Register the interrupt handler.
   value = request_irq (KEY_IRQ, (irq_handler_t) irq_handler, IRQF_SHARED,"pushbutton_irq_handler", (void *) (irq_handler));
   return value;
}
static void __exit cleanup_pushbutton_handler(void)
{
   iounmap (LW_virtual);
   *LEDR_ptr = 0; // Turn off LEDs and de-register irq handler
   free_irq (KEY_IRQ, (void*) irq_handler);
}
module_init(initialize_pushbutton_handler);
module_exit(cleanup_pushbutton_handler);