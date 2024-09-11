#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <asm/io.h>
#include <asm/uaccess.h>
#include <linux/interrupt.h>
#include "../address_map_arm.h"
#include "../interrupt_ID.h"

/* This kernel module provides two character device drivers. One driver controls the LEDR
 * lights. To illuminate the lights the user writes a three-character message, representing 
 * hexadecimal digits, to /dev/LEDR. For example, writing 201 to the file turns on LEDR9 and
 * LEDR0, and writing 3FE turns on all lights except LEDR0. The other driver controls the
 * seven-segment displays HEX5 - HEX0. To use the displays the user writes a six-character
 * message, representing binary coded decimal (BCD) digits, to /dev/HEX. The six decimal digits
 * will be shown on the seven-segment displays. */

/* seven segment display codes for decimal digits */
char seg7[10] =	{0b00111111, 0b00000110, 0b01011011, 0b01001111, 0b01100110, 
						 0b01101101, 0b01111101, 0b00000111, 0b01111111, 0b01100111};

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

	
	// Allocate and initialize the char device

   
	// Add the character device to the kernel

	
	// Add the class to the kernel


	/* START of code to make HEX port character device driver */
	/* First, get a device number. Get one minor number (0) */

	
	// Allocate and initialize the char device

   
	// Add the character device to the kernel

	
	// Add the class to the kernel

	/* END of code to make the character device drivers */

	/* START of code to set up virtual port addresses */
	// generate a virtual address for the FPGA lightweight bridge

	// Set up the LEDR and HEX ports
				// LEDR port base address
				// HEX3_0 port base address
				// HEX5_4 port base address

	// clear the display

	return 0;
}
// END TODO 1 

//TODO 2 Remove both drivers
/* Remove the character device driver */
static void __exit stop_driver(void)
{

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
	char HEX_string[HEX_SIZE + 1]; 			// extra byte is for a NULL terminator
	size_t bytes;
	unsigned d5, d4, d3, d2, d1, d0;
	unsigned H4, H8;
	int i, error, help, raw;

	bytes = length;
	if (bytes > HEX_SIZE)						// can copy all at once, or not?
		bytes = HEX_SIZE;
	if (copy_from_user (HEX_string, buffer, bytes) != 0)
		printk (KERN_ERR "/dev/%s: copy_from_user unsuccessful\n", HEX_DEV);

	help = 0; raw = 0; 
	HEX_string[bytes] = '\0';					// NULL terminate
	if (HEX_string[0] == '-')
	{
		if ()
			help = 1;
		else if ()
			raw = 1;
	}
	if (help) //Show usage 
	{

	}
	else if (raw)
	{
		if ()
			printk (KERN_ERR "/dev/%s: bad argument %s\n", HEX_DEV, HEX_string);
		else
		{

		}
	}
	else
	{
		/* error check the string */
		// .....
		if (!error)
		{

		}
		else
			printk (KERN_ERR "/dev/%s: bad argument %s\n", HEX_DEV, HEX_string);
	}
	return length; // return length, even though only the first HEX_SIZE bytes of buffer are used
}
//END TODO 5 

MODULE_LICENSE("GPL");
// TODO 6: Initialize and stop the drivers

// END TODO 6
