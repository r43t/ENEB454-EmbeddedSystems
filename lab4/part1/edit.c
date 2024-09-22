#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/interrupt.h>
#include <asm/io.h>
#include <asm/uaccess.h>
#include "address_map_arm.h"
#include "interrupt_ID.h"

#define SUCCESS 0
#define STOPWATCH_DEV "stopwatch"
#define STOPWATCH_SIZE 8  // message size for the stopwatch device
#define TIMER0_BASE 0x00002000
#define TIMER0_COUNTER_LOW (TIMER0_BASE + 0x0)   // Lower 16 bits of the counter
#define TIMER0_COUNTER_HIGH (TIMER0_BASE + 0x2)  // Upper 16 bits of the counter
#define TIMER0_CONTROL (TIMER0_BASE + 0x4)        // Control register
#define TIMER0_STATUS (TIMER0_BASE + 0x6)         // Status register
#define TIMER0_IRQ 72

static dev_t stopwatch_dev_no = 0;
static struct cdev *stopwatch_cdev = NULL;
static struct class *stopwatch_class = NULL;

volatile int *timer0_ptr;   // virtual pointer to the timer register
volatile int *HEX3_HEX0_ptr; // virtual pointer for HEX3_HEX0
volatile int *HEX5_HEX4_ptr; // virtual pointer for HEX5_HEX4

static int hundredths = 99, seconds = 59, minutes = 59; 
static int runtime = 0;
static int seg7[10] = {0b00111111, 0b00000110, 0b01011011, 0b01001111,
                       0b01100110, 0b01101101, 0b01111101, 0b00000111,
                       0b01111111, 0b01100111}; // 7-segment display encoding

// Function declarations for the character device driver
static int stopwatch_device_open(struct inode *, struct file *);
static int stopwatch_device_release(struct inode *, struct file *);
static ssize_t stopwatch_device_read(struct file *, char *, size_t, loff_t *);
static ssize_t stopwatch_device_write(struct file *, const char *, size_t, loff_t *);
void get_current_stopwatch_time(char *current_time);
void initialize_timer(void);

static struct file_operations stopwatch_fops = {
   .owner = THIS_MODULE,
   .open = stopwatch_device_open,
   .read = stopwatch_device_read,
   .write = stopwatch_device_write,
   .release = stopwatch_device_release
};

void initialize_timer(void) {
    // Set the timer to count down from 100 (for 1/100 seconds)
    *(volatile unsigned short *)(timer0_ptr + TIMER0_COUNTER_LOW) = 100;  // Set lower 16 bits
    *(volatile unsigned short *)(timer0_ptr + TIMER0_COUNTER_HIGH) = 0;    // Set upper 16 bits to 0

    // Set the control register: start the timer and enable interrupts
    *(volatile unsigned short *)(timer0_ptr + TIMER0_CONTROL) = 0x0003; // START = 1, CONT = 1

    // Clear any existing timer interrupt
    *(volatile unsigned short *)(timer0_ptr + TIMER0_STATUS) = 0x0000; // Clear TO bit
}

// Cleanup functions
static void cleanup_mapping(void) {
    if (timer0_ptr) {
        iounmap(timer0_ptr);
    }
    if (HEX5_HEX4_ptr) {
        iounmap(HEX5_HEX4_ptr);
    }
    if (HEX3_HEX0_ptr) {
        iounmap(HEX3_HEX0_ptr);
    }
}
static void cleanup_device(void) {
    if (stopwatch_class) {
        device_destroy(stopwatch_class, stopwatch_dev_no);
        class_destroy(stopwatch_class);
    }
}
static void cleanup_cdev(void) {
    if (stopwatch_cdev) {
        cdev_del(stopwatch_cdev);
    }
}
static void cleanup_chrdev(void) {
    unregister_chrdev_region(stopwatch_dev_no, 1);
}

// Timer interrupt handler
static irqreturn_t timer_isr(int irq, void *dev_id) {
   // Clear the interrupt status from the timer by writing 0
   *(volatile unsigned short *)(timer0_ptr + TIMER0_STATUS) = 0x0000; // Clear TO bit

   // Check if the timer is running and time has not reached 00:00:00
   if (runtime && (minutes > 0 || seconds > 0 || hundredths > 0)) {
      // Decrement the time (hundredths first)
      if (hundredths > 0) {
         hundredths--;
      } else {
         hundredths = 99; // Reset hundredths
         if (seconds > 0) {
            seconds--;
         } else {
            seconds = 59; // Reset seconds
            if (minutes > 0) {
               minutes--; // Decrement minutes
            } else {
               // If minutes reach zero, stop the timer
               runtime = 0; // Stop the stopwatch
            }
         }
      }

      // Update HEX displays for minutes, seconds, and hundredths
      *HEX5_HEX4_ptr = (seg7[minutes / 10] << 8) | seg7[minutes % 10];
      *HEX3_HEX0_ptr = (seg7[seconds / 10] << 24) | (seg7[seconds % 10] << 16) | (seg7[hundredths / 10] << 8) | seg7[hundredths % 10];
   }

   return IRQ_HANDLED; // Acknowledge that the interrupt was handled
}

// Initialize the stopwatch driver
static int __init init_stopwatch_driver(void) {
   int err = 0;

   // Allocate a device number
   err = alloc_chrdev_region(&stopwatch_dev_no, 0, 1, STOPWATCH_DEV);
   if (err < 0) {
      printk(KERN_ERR "/dev/%s: alloc_chrdev_region() failed\n", STOPWATCH_DEV);
      return err;
   }

   // Allocate and initialize the character device
   stopwatch_cdev = cdev_alloc();
   stopwatch_cdev->ops = &stopwatch_fops;
   stopwatch_cdev->owner = THIS_MODULE;

   // Add the character device to the kernel
   err = cdev_add(stopwatch_cdev, stopwatch_dev_no, 1);
   if (err < 0) {
      printk(KERN_ERR "/dev/%s: cdev_add() failed\n", STOPWATCH_DEV);
      goto cleanup_chrdev;  // Clean up on error
   }

   // Add the class to the kernel
   stopwatch_class = class_create(THIS_MODULE, STOPWATCH_DEV);
   if (IS_ERR(stopwatch_class)) {
      printk(KERN_ERR "Failed to create class\n");
      goto cleanup_cdev;
   }

   if (!device_create(stopwatch_class, NULL, stopwatch_dev_no, NULL, STOPWATCH_DEV)) {
      class_destroy(stopwatch_class);
      goto cleanup_cdev;
   }

   // Map the virtual addresses for the timer and HEX displays
   timer0_ptr = ioremap_nocache(LW_BRIDGE_BASE + TIMER0_BASE, 0x20);
   HEX5_HEX4_ptr = ioremap_nocache(LW_BRIDGE_BASE + HEX5_HEX4_BASE, 0x10);
   HEX3_HEX0_ptr = ioremap_nocache(LW_BRIDGE_BASE + HEX3_HEX0_BASE, 0x10);

   // Check for mapping errors
   if (!timer0_ptr || !HEX5_HEX4_ptr || !HEX3_HEX0_ptr) {
      printk(KERN_ERR "Failed to map memory for timer or HEX displays\n");
      goto cleanup_device;
   }

   // Set initial stopwatch values
   hundredths = 99;
   seconds = 59;
   minutes = 59;

   // Initialize the timer
   *(volatile unsigned short *)(timer0_ptr + TIMER0_COUNTER_LOW) = 100; // Set count to 100 for 1/100 seconds
   *(volatile unsigned short *)(timer0_ptr + TIMER0_COUNTER_HIGH) = 0;   // Set upper 16 bits to 0

   // Set control register: start the timer and enable interrupts
   *(volatile unsigned short *)(timer0_ptr + TIMER0_CONTROL) = 0x0003; // START = 1, CONT = 1

   // Clear any existing timer interrupt
   *(volatile unsigned short *)(timer0_ptr + TIMER0_STATUS) = 0x0000; // Clear TO bit

   // Set up interrupt handler for the timer
   err = request_irq(TIMER0_IRQ, timer_isr, IRQF_SHARED, "stopwatch_timer", NULL);
   if (err != 0) {
      printk(KERN_ERR "Error requesting IRQ %d\n", TIMER0_IRQ);
      goto cleanup_mapping;
   }

   // Start the stopwatch
   runtime = 1;  // Set the flag to indicate the timer is running

   printk(KERN_INFO "Stopwatch driver initialized and started\n");
   return 0;

cleanup_mapping:
    cleanup_mapping();
cleanup_device:
    cleanup_device();
cleanup_cdev:
    cleanup_cdev();
cleanup_chrdev:
    cleanup_chrdev();
    return err;
}

// Clean up the stopwatch driver
static void __exit stop_stopwatch_driver(void) {
   if (stopwatch_class) {
      device_destroy(stopwatch_class, stopwatch_dev_no);
      class_destroy(stopwatch_class);
   }
   if (stopwatch_cdev) {
      cdev_del(stopwatch_cdev);
   }
   unregister_chrdev_region(stopwatch_dev_no, 1);

   // Unmap the timer memory and free the IRQ
   cleanup_mapping();
   free_irq(TIMER0_IRQ, NULL);
   printk(KERN_INFO "Stopwatch driver removed\n");
}

// File operation functions
static int stopwatch_device_open(struct inode *inode, struct file *file) {
   return SUCCESS;
}

static int stopwatch_device_release(struct inode *inode, struct file *file) {
   return 0;
}

// Reading the current stopwatch value
static ssize_t stopwatch_device_read(struct file *filp, char *buffer, size_t length, loff_t *offset) {
    char current_time[10]; // Format: MM:SS:DD
    size_t time_len;

    // Get the current stopwatch time as a string
    get_current_stopwatch_time(current_time);
    time_len = strlen(current_time);
    
    // Check if the offset is beyond the length of the data
    if (*offset >= time_len) {
        return 0; // End of file
    }
    
    // Adjust length if necessary
    if (length > time_len - *offset) {
        length = time_len - *offset;
    }
    
    // Copy the current time to the user buffer
    if (copy_to_user(buffer, current_time + *offset, length)) {
        return -EFAULT; // Error copying to user space
    }
    
    *offset += length; // Update the offset
    return length; // Return the number of bytes read
}

// Writing to the stopwatch (for starting/stopping/reset)
static ssize_t stopwatch_device_write(struct file *filp, const char *buffer, size_t length, loff_t *offset) {
   char command[10];  // Command buffer to hold the input

   // Check for command length
   if (length >= sizeof(command)) {
      return -EINVAL; // Invalid argument if the input is too long
   }

   // Copy data from user space to kernel space
   if (copy_from_user(command, buffer, length)) {
      return -EFAULT;  // Return an error if the copy fails
   }
   command[length] = '\0';  // Null-terminate the command string

   // Strip the newline character if present
   size_t cmd_length = strlen(command);
   if (cmd_length > 0 && command[cmd_length - 1] == '\n') {
       command[cmd_length - 1] = '\0';
   }

   // Handle the received command
   if (strcmp(command, "start") == 0) {
      if (!runtime) {
         runtime = 1;  // Set the flag to indicate the timer is running
         *timer0_ptr |= 0x1;  // Enable the timer interrupt
         printk(KERN_INFO "Stopwatch started\n");
      }
   } 
   else if (strcmp(command, "stop") == 0) {
      if (runtime) {
         runtime = 0;  // Clear the flag to indicate the timer is stopped
         *timer0_ptr &= ~0x1;  // Disable the timer interrupt
         printk(KERN_INFO "Stopwatch stopped\n");
      }
   } 
   else if (strcmp(command, "reset") == 0) {
      // Reset the stopwatch to 59:59:99
      hundredths = 99;
      seconds = 59;
      minutes = 59;

      // Update the HEX displays
      *HEX5_HEX4_ptr = (seg7[minutes / 10] << 8) | seg7[minutes % 10];
      *HEX3_HEX0_ptr = (seg7[seconds / 10] << 24) | (seg7[seconds % 10] << 16)
                       | (seg7[hundredths / 10] << 8) | seg7[hundredths % 10];

      printk(KERN_INFO "Stopwatch reset to 59:59:99\n");
   } 
   else {
      printk(KERN_WARNING "Invalid command: %s\n", command);
      return -EINVAL;  // Return an error if the command is invalid
   }

   return length;  // Return the number of bytes written
}

// Get the current stopwatch time
void get_current_stopwatch_time(char *current_time) {
    snprintf(current_time, 10, "%02d:%02d:%02d", minutes, seconds, hundredths);
}

module_init(init_stopwatch_driver);
module_exit(stop_stopwatch_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("A simple stopwatch driver");
MODULE_VERSION("1.0");
