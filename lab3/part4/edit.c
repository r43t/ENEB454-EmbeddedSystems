#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <asm/io.h>
#include <asm/uaccess.h>
#include <linux/interrupt.h>
#include "address_map_arm.h"
#include "interrupt_ID.h"

char seg7[10] = {0b00111111, 0b00000110, 0b01011011, 0b01001111, 0b01100110, 0b01101101, 0b01111101, 0b00000111, 0b01111111, 0b01100111};

static int total_sum = 0;  // Running sum of the switch values

void *LW_virtual;
volatile int *LEDR_ptr, *HEX3_HEX0_ptr, *HEX5_HEX4_ptr, *SW_ptr;
volatile int *KEY_ptr;

irq_handler_t irq_handler(int irq, void *dev_id, struct pt_regs *regs) {
    int switch_value = *SW_ptr & 0x3FF;  // Read SW switches (10 bits)
    total_sum += switch_value;  // Add the switch value to the running sum

    // Update the LEDR with the current switch value
    *LEDR_ptr = switch_value;

    // Convert total_sum to BCD for HEX display (up to 6 digits)
    unsigned d5, d4, d3, d2, d1, d0;
    d5 = (total_sum / 100000) % 10;
    d4 = (total_sum / 10000) % 10;
    d3 = (total_sum / 1000) % 10;
    d2 = (total_sum / 100) % 10;
    d1 = (total_sum / 10) % 10;
    d0 = total_sum % 10;

    // Update HEX displays
    *HEX5_HEX4_ptr = (seg7[d5] << 8) | seg7[d4];  // HEX5 and HEX4
    *HEX3_HEX0_ptr = (seg7[d3] << 24) | (seg7[d2] << 16) | (seg7[d1] << 8) | seg7[d0];  // HEX3-HEX0

    return (irq_handler_t) IRQ_HANDLED;
}

static int __init init_driver(void) {
    // Mapping and initialization (similar to Code 1)
    LW_virtual = ioremap_nocache(LW_BRIDGE_BASE, LW_BRIDGE_SPAN);
    LEDR_ptr = (volatile int *)(LW_virtual + LEDR_BASE);
    HEX3_HEX0_ptr = (volatile int *)(LW_virtual + HEX3_HEX0_BASE);
    HEX5_HEX4_ptr = (volatile int *)(LW_virtual + HEX5_HEX4_BASE);
    SW_ptr = (volatile int *)(LW_virtual + SW_BASE);
    KEY_ptr = (volatile int *)(LW_virtual + KEY_BASE);

    // Clear displays
    *LEDR_ptr = 0;
    *HEX3_HEX0_ptr = 0;
    *HEX5_HEX4_ptr = 0;

    // Request IRQ for KEY
    request_irq(KEY_IRQ, (irq_handler_t) irq_handler, IRQF_SHARED, "key_irq_handler", (void *)(irq_handler));

    return 0;
}

static void __exit stop_driver(void) {
    // Cleanup (similar to Code 1)
    free_irq(KEY_IRQ, (void *)(irq_handler));
    iounmap(LW_virtual);
}

MODULE_LICENSE("GPL");
module_init(init_driver);
module_exit(stop_driver);
