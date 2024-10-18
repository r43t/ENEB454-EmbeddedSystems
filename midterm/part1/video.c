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

// START of declarations needed for the character device drivers
static int VGA_device_open (struct inode *, struct file *);
static int VGA_device_release (struct inode *, struct file *);
static ssize_t VGA_device_read (struct file *, char *, size_t, loff_t *);
static ssize_t VGA_device_write(struct file *, const char *, size_t, loff_t *);

void plot_pixel(int x, int y, short int color);
void get_screen_specs (volatile int * pixel_ctrl_ptr);
void clear_screen(void);

#define SUCCESS 0
#define VGA_DEV "VGA"
#define VGA_BYTES 2		// number of bytes returned when read
#define VGA_SIZE 64		// used for writing commands

static dev_t VGA_dev_no = 0;
static struct cdev *VGA_cdev = NULL;
static struct class *VGA_class = NULL;

static struct file_operations VGA_fops = {
	.owner = THIS_MODULE,
	.read = VGA_device_read,
	.write = VGA_device_write,
	.open = VGA_device_open,
	.release = VGA_device_release
};
// END of declarations needed for the character device drivers

// START of declarations for the pixel buffer
void *LW_virtual;				// used to map physical addresses for the light-weight bridge
volatile int * pixel_ctrl_ptr;			// virtual address of pixel buffer controller
int pixel_buffer;
int resolution_x, resolution_y;        // VGA screen size

// END of declarations for the ports

/* Code to initialize the drivers */
static int __init start_video(void)
{
	int err = 0;

	/* START of code to make VGA character device driver */
	/* First, get a device number. Get one minor number (0) */
	err = alloc_chrdev_region (&VGA_dev_no, 0, 1, VGA_DEV);
	if (err < 0) {
		printk (KERN_ERR "/dev/%s: alloc_chrdev_region() failed\n", VGA_DEV);
		return err;
	}

	// Allocate and initialize the char device
	VGA_cdev = cdev_alloc (); 
	VGA_cdev->ops = &VGA_fops; 
	VGA_cdev->owner = THIS_MODULE; 
   
	// Add the character device to the kernel
	err = cdev_add (VGA_cdev, VGA_dev_no, 1);
	if (err < 0) {
		printk (KERN_ERR "/dev/%s: cdev_add() failed\n", VGA_DEV);
		unregister_chrdev_region(VGA_dev_no, 1);
		return err;
	}
	
	// Add the class to the kernel
	VGA_class = class_create (THIS_MODULE, VGA_DEV);
	device_create (VGA_class, NULL, VGA_dev_no, NULL, VGA_DEV);
	printk (KERN_INFO "VGA driver added\n");

	/* END of code to make a character device driver */

	/* START of code to set up virtual port addresses */
	// generate a virtual address for the FPGA lightweight bridge
	LW_virtual = ioremap_nocache (LW_BRIDGE_BASE, LW_BRIDGE_SPAN);
   if (!LW_virtual) {
      printk(KERN_ERR "Error: ioremap_nocache returned NULL\n");
   }

   // Create virtual memory access to the pixel buffer controller
   pixel_ctrl_ptr = (volatile int *)(LW_virtual + PIXEL_BUF_CTRL_BASE);
   get_screen_specs(pixel_ctrl_ptr);   // determine X, Y screen size

   // Create virtual memory access to the pixel buffer
   pixel_buffer = (int)ioremap_nocache(0xC8000000, 0x0003FFFF);
   if (!pixel_buffer) {
      printk(KERN_ERR "Error: ioremap_nocache returned NULL\n");
   }

   // Erase the pixel buffer
   clear_screen();

	return 0;
}

/* Remove the character device drivers */
static void __exit stop_video(void)
{
   if(LW_virtual) {
		iounmap (LW_virtual);
	}
	if(pixel_buffer) {
		iounmap ((void *)pixel_buffer);
	}
	if (VGA_class) {
		/* Remove the device from the kernel */
		device_destroy(VGA_class, VGA_dev_no);  // Destroy the device
		class_destroy(VGA_class);        // Remove the class
	}
	if (VGA_cdev) {
		cdev_del(VGA_cdev);					// Delete the structure
	}
	unregister_chrdev_region(VGA_dev_no, 1); // Unregister the device number
}

void get_screen_specs (volatile int * pixel_ctrl_ptr) 
{
	resolution_x = 320; // width of pixel buffer
	resolution_y = 240; // height of pixel buffer
}

void clear_screen() 
{
	int x, y;
   for (x = 0; x < resolution_x; x++) {
      for (y = 0; y < resolution_y; y++) {
         plot_pixel(x, y, 0); // Black color
      }
   }
}

void plot_pixel(int x, int y, short int color) 
{
	if (x >= 0 && x < resolution_x && y >= 0 && y < resolution_y) {
		volatile int *pixel_address = (volatile int *)(pixel_buffer + (y * resolution_x + x));
		*pixel_address = color;
	} else {
		printk(KERN_ERR "Attempted to plot pixel out of bounds: (%d, %d)\n", x, y);
	}
}

/* Called when a process opens the VGA driver */
static int VGA_device_open(struct inode *inode, struct file *file)
{
	return SUCCESS;
}

/* Called when a process closes the VGA driver */
static int VGA_device_release(struct inode *inode, struct file *file)
{
	return 0;
}

static ssize_t VGA_device_read(struct file *filp, char *buffer, size_t length, loff_t *offset)
{
	short int color;
	int x, y;
	// Ensure that we do not read more than requested length or the pixel buffer size
	if (*offset >= resolution_x * resolution_y) {
		return 0; // No more data to read
	}

	// Calculate the pixel coordinates based on the offset
	x = (*offset % resolution_x); // Get x position
	y = (*offset / resolution_x); // Get y position

	// Read the pixel color from the pixel buffer
	// Assuming pixel_buffer is mapped correctly and points to the pixel data
	color = *((volatile short int *)(pixel_buffer) + (y * resolution_x + x));

	// Copy the pixel color to the user buffer
	if (copy_to_user(buffer, &color, VGA_BYTES)) {
		return -EFAULT; // Error copying data to user space
	}

	*offset += VGA_BYTES; // Increment the offset for the next read
	return VGA_BYTES; // Return the number of bytes read
}


static ssize_t VGA_device_write(struct file *filp, const char *buffer, size_t length, loff_t *offset)
{
	char vga_string[VGA_SIZE];
	int x, y;
	short int color;  // Change color to short int for pixel data
	
	if (length > VGA_SIZE - 1) { // -1 to ensure room for null termination
		return -EINVAL; // Command too long
	}
	
	if (copy_from_user(vga_string, buffer, length)) {
		return -EFAULT;
	}
	
	vga_string[length] = '\0'; // Ensure null termination

	if (strncmp(vga_string, "clear", 5) == 0) {
		clear_screen();
	} else if (sscanf(vga_string, "pixel %d,%d %hd", &x, &y, &color) == 3) { // Use %hd for short int
		if (x >= 0 && x < resolution_x && y >= 0 && y < resolution_y) {
			plot_pixel(x, y, color); // Call to plot the pixel
		} else {
			printk(KERN_ERR "/dev/%s: Invalid pixel coordinates\n", VGA_DEV);
			return -EINVAL;
		}
	} else {
		printk(KERN_ERR "/dev/%s: Invalid command\n", VGA_DEV);
		return -EINVAL;
	}

	return length; // Return the number of bytes written
}


MODULE_LICENSE("GPL");

module_init(start_video);
module_exit(stop_video);
