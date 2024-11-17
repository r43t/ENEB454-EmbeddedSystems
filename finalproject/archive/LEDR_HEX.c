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

/* This kernel module provides two character device drivers. One driver controls the LEDR
 * lights. To illuminate the lights the user writes a three-character message, representing 
 * hexadecimal digits, to /dev/LEDR. For example, writing 201 to the file turns on LEDR9 and
 * LEDR0, and writing 3FE turns on all lights except LEDR0. The other driver controls the
 * seven-segment displays HEX5 - HEX0. To use the displays the user writes a six-character
 * message, representing binary coded decimal (BCD) digits, to /dev/HEX. The six decimal digits
 * will be shown on the seven-segment displays. */

/* seven segment display codes for decimal digits */
char seg7[10] =	{0b00111111, 0b00000110, 0b01011011, 0b01001111, 0b01100110, 0b01101101, 0b01111101, 0b00000111, 0b01111111, 0b01100111};

// START of declarations needed for the character device drivers
static int LEDR_device_open (struct inode *, struct file *);
static int LEDR_device_release (struct inode *, struct file *);
static ssize_t LEDR_device_write(struct file *, const char *, size_t, loff_t *);

static int HEX_device_open (struct inode *, struct file *);
static int HEX_device_release (struct inode *, struct file *);
static ssize_t HEX_device_write(struct file *, const char *, size_t, loff_t *);

#define SUCCESS 0
#define LEDR_DEV "LEDR"
#define HEX_DEV "HEX"
#define LEDR_SIZE 3			// message size for writing to device
#define HEX_SIZE 16			// message size for writing to device

static dev_t LEDR_dev_no = 0;
static struct cdev *LEDR_cdev = NULL;
static struct class *LEDR_class = NULL;

static dev_t HEX_dev_no = 0;
static struct cdev *HEX_cdev = NULL;
static struct class *HEX_class = NULL;

static struct file_operations LEDR_fops = {
	.owner = THIS_MODULE,
	.open = LEDR_device_open,
	.write = LEDR_device_write,
	.release = LEDR_device_release
};

static struct file_operations HEX_fops = {
	.owner = THIS_MODULE,
	.open = HEX_device_open,
	.write = HEX_device_write,
	.release = HEX_device_release
};
// END of declarations needed for the character device drivers

// START of declarations for the LEDR and HEX ports
void *LW_virtual;             	// used to map physical addresses for the light-weight bridge
volatile int * LEDR_ptr;			// virtual pointer to LEDR port
volatile int * HEX3_HEX0_ptr; 	// virtual pointer to HEX displays
volatile int * HEX5_HEX4_ptr; 	// virtual pointer to HEX displays

// END of declarations for ports

//TODO 1: Initialize both drivers following the comments
/* Code to initialize the drivers */
static int __init init_driver(void)
{
	int err = 0;

	/* START of code to make LEDR port character device driver */
	/* First, get a device number. Get one minor number (0) */
	err = alloc_chrdev_region (&LEDR_dev_no, 0, 1, LEDR_DEV);
	if (err < 0) {
		printk (KERN_ERR "/dev/%s: alloc_chrdev_region() failed\n", LEDR_DEV);
		return err;
	}
	// Allocate and initialize the char device
	LEDR_cdev = cdev_alloc (); 
	LEDR_cdev->ops = &LEDR_fops; 
	LEDR_cdev->owner = THIS_MODULE;
	// Add the character device to the kernel
	err = cdev_add (LEDR_cdev, LEDR_dev_no, 1);
	if (err < 0) {
		printk (KERN_ERR "/dev/%s: cdev_add() failed\n", LEDR_DEV);
		return err;
	}
	// Add the class to the kernel
	LEDR_class = class_create (THIS_MODULE, LEDR_DEV);
	device_create (LEDR_class, NULL, LEDR_dev_no, NULL, LEDR_DEV);
	printk (KERN_INFO "LEDR driver added\n");
	/* START of code to make HEX port character device driver */
	/* First, get a device number. Get one minor number (0) */
	err = alloc_chrdev_region (&HEX_dev_no, 0, 1, HEX_DEV);
	if (err < 0) {
		printk (KERN_ERR "/dev/%s: alloc_chrdev_region() failed\n", HEX_DEV);
		return err;
	}
	// Allocate and initialize the char device
	HEX_cdev = cdev_alloc (); 
	HEX_cdev->ops = &HEX_fops; 
	HEX_cdev->owner = THIS_MODULE;
	// Add the character device to the kernel
	err = cdev_add (HEX_cdev, HEX_dev_no, 1);
	if (err < 0) {
		printk (KERN_ERR "/dev/%s: cdev_add() failed\n", HEX_DEV);
		return err;
	}
	// Add the class to the kernel
	HEX_class = class_create (THIS_MODULE, HEX_DEV);
	device_create (HEX_class, NULL, HEX_dev_no, NULL, HEX_DEV);
	printk (KERN_INFO "HEX driver added\n");
	/* END of code to make the character device drivers */

	/* START of code to set up virtual port addresses */
	// generate a virtual address for the FPGA lightweight bridge
	LW_virtual = ioremap_nocache (LW_BRIDGE_BASE, LW_BRIDGE_SPAN);
	// Set up the LEDR and HEX ports
	LEDR_ptr = (volatile int *)(LW_virtual + LEDR_BASE); // LEDR port base address
	HEX3_HEX0_ptr = (volatile int *)(LW_virtual + HEX3_HEX0_BASE); // HEX3_0 port base address
	HEX5_HEX4_ptr = (volatile int *)(LW_virtual + HEX5_HEX4_BASE); // HEX5_4 port base address

	// clear the display
	*LEDR_ptr = 0;			// clear LEDR
	*HEX3_HEX0_ptr = 0;	// clear HEX3_HEX0 displays
	*HEX5_HEX4_ptr = 0;	// clear HEX5_HEX4 displays
	return 0;
}
// END TODO 1 

//TODO 2 Remove both drivers
/* Remove the character device driver */
static void __exit stop_driver(void)
{
	if (LEDR_class) {
      device_destroy(LEDR_class, LEDR_dev_no);  // Remove the device node for /dev/LEDR
      class_destroy(LEDR_class);               // Destroy the class for /dev/LEDR
   }
   if (LEDR_cdev) {
      cdev_del(LEDR_cdev);                     // Remove the char device from the system
   }
   unregister_chrdev_region(LEDR_dev_no, 1);    // Release the allocated device number
   printk(KERN_INFO "LEDR driver removed\n");

   /* START of code to remove HEX character device driver */
   if (HEX_class) {
      device_destroy(HEX_class, HEX_dev_no);   // Remove the device node for /dev/HEX
      class_destroy(HEX_class);                // Destroy the class for /dev/HEX
   }
   if (HEX_cdev) {
      cdev_del(HEX_cdev);                      // Remove the char device from the system
   }
   unregister_chrdev_region(HEX_dev_no, 1);     // Release the allocated device number
   printk(KERN_INFO "HEX driver removed\n");

   /* Unmap the virtual memory */
   if (LW_virtual) {
      iounmap(LW_virtual);                     // Unmap the virtual memory for the lightweight bridge
      printk(KERN_INFO "Memory unmapped\n");
   }
}
//END TODO 2 

/* Called when a process opens the LEDR driver */
static int LEDR_device_open(struct inode *inode, struct file *file)
{
	return SUCCESS;
}

/* Called when a process closes the LEDR driver */
static int LEDR_device_release(struct inode *inode, struct file *file)
{
	return 0;
}

//TODO 3: Write to the LEDR driver
/* Called when a process writes to the LEDR driver. Only the first LEDR_SIZE characters of
 * the user message (buffer) are used. */
static ssize_t LEDR_device_write(struct file *filp, const char *buffer, size_t length, 
	loff_t *offset)
{
	char LEDR_string[LEDR_SIZE + 1];  // buffer for the LEDR input (extra byte for NULL terminator)
   unsigned int led_value;           // store the converted LEDR value
   size_t bytes;                     // number of bytes to process

   // Determine how many bytes to copy (use at most LEDR_SIZE characters)
   bytes = length < LEDR_SIZE ? length : LEDR_SIZE;
    
   // Copy the data from user space
   if (copy_from_user(LEDR_string, buffer, bytes) != 0) {
      printk(KERN_ERR "/dev/%s: copy_from_user unsuccessful\n", LEDR_DEV);
      return -EFAULT;  // Return an error if the copy fails
   }
    
   LEDR_string[bytes] = '\0';  // NULL-terminate the string

   // Convert the string to an unsigned integer (hexadecimal format)
   if (kstrtouint(LEDR_string, 16, &led_value) != 0) {
      printk(KERN_ERR "/dev/%s: invalid input %s\n", LEDR_DEV, LEDR_string);
      return -EINVAL;  // Return an error if the input is not a valid hex string
   }
    
   // Write the value to the LEDR register (turn on/off the corresponding LEDs)
   *LEDR_ptr = led_value;

   printk(KERN_INFO "/dev/%s: LEDR set to %03X\n", LEDR_DEV, led_value);

   // Return the number of bytes written
   return length;
}
//END TODO 3 

/* Called when a process opens the HEX driver */
static int HEX_device_open(struct inode *inode, struct file *file)
{
	return SUCCESS;
}

/* Called when a process closes the HEX driver */
static int HEX_device_release(struct inode *inode, struct file *file)
{
	return 0;
}

//TODO 4: Write to the LEDR driver
/* Called when a process writes to the HEX driver. Only the first HEX_SIZE characters of the
 * user message (buffer) are used. Valid data is:
 *    --, which causes usage info to be printed, or
 *    -r HHHH HHHHHHHH, which sends raw hexadecimal data to the hex displays, or
 *    DDDDDD, where each D represents a decimal digit */
static ssize_t HEX_device_write(struct file *filp, const char *buffer, size_t length, 
	loff_t *offset)
{
	char HEX_string[HEX_SIZE + 1];  // extra byte for NULL terminator
   unsigned d5, d4, d3, d2, d1, d0;
   unsigned H4, H8;
   size_t bytes;
   int i, help = 0, raw = 0, error = 0;

   // Limit the length of the input to HEX_SIZE
   bytes = (length < HEX_SIZE) ? length : HEX_SIZE;

   // Copy the data from the user space
   if (copy_from_user(HEX_string, buffer, bytes) != 0) {
      printk(KERN_ERR "/dev/%s: copy_from_user unsuccessful\n", HEX_DEV);
      return -EFAULT;
   }

   HEX_string[bytes] = '\0';  // NULL-terminate the string

   // Check for the help or raw commands
   if (HEX_string[0] == '-') {
      if (HEX_string[1] == '-' && strlen(HEX_string) == 2) {
         help = 1;
      } else if (HEX_string[1] == 'r' && strlen(HEX_string) == 12) {
         raw = 1;
      }
   }

   if (help) {
      // Display usage information
      printk(KERN_INFO "Usage: -- for help, -r HHHH HHHHHHHH for raw hex, or DDDDDD for decimal input.\n");
   } 
   else if (raw) {
      // Parse raw hex values for the displays
      if (sscanf(HEX_string + 3, "%4x %8x", &H4, &H8) == 2) {
         *HEX5_HEX4_ptr = H4;  // Set HEX5-4 displays
         *HEX3_HEX0_ptr = H8;  // Set HEX3-0 displays
         printk(KERN_INFO "/dev/%s: raw HEX set to %04X %08X\n", HEX_DEV, H4, H8);
      } else {
         printk(KERN_ERR "/dev/%s: invalid raw hex input %s\n", HEX_DEV, HEX_string);
         return -EINVAL;  // Return error if invalid
      }
   } else {
      // Assume the input is a string of 6 decimal digits
      for (i = 0; i < 6; i++) {
         if (HEX_string[i] < '0' || HEX_string[i] > '9') {
            error = 1;
            break;
         }
      }

      if (!error) {
         sscanf(HEX_string, "%1u%1u%1u%1u%1u%1u", &d5, &d4, &d3, &d2, &d1, &d0);
         *HEX5_HEX4_ptr = (seg7[d5] << 8) | seg7[d4];  // HEX5 and HEX4
         *HEX3_HEX0_ptr = (seg7[d3] << 24) | (seg7[d2] << 16) | (seg7[d1] << 8) | seg7[d0];  // HEX3-HEX0
         printk(KERN_INFO "/dev/%s: decimal digits set to %d%d%d%d%d%d\n", HEX_DEV, d5, d4, d3, d2, d1, d0);
      } else {
         printk(KERN_ERR "/dev/%s: bad argument %s\n", HEX_DEV, HEX_string);
         return -EINVAL;
      }
   }

   return length;  // Return the number of bytes written
}
//END TODO 4 

MODULE_LICENSE("GPL");
// TODO 5: Initialize and stop the drivers
module_init(init_driver); 
module_exit(stop_driver); 
// END TODO 5
