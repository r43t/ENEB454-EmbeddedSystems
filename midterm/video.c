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
volatile int *vga_ptr;  // Declare vga_ptr
volatile int *pixel_buffer;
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
		return err;
	}
	
	// Add the class to the kernel
	VGA_class = class_create (THIS_MODULE, VGA_DEV);
	device_create (VGA_class, NULL, VGA_dev_no, NULL, VGA_DEV );
	printk (KERN_INFO "VGA driver added\n");

	/* END of code to make a character device driver */

	/* START of code to set up virtual port addresses */
	// generate a virtual address for the FPGA lightweight bridge
	LW_virtual = ioremap_nocache (LW_BRIDGE_BASE, LW_BRIDGE_SPAN);
   if (LW_virtual == 0) {
      printk(KERN_ERR "Error: ioremap_nocache returned NULL\n");
   }

   // Create virtual memory access to the pixel buffer controller
   pixel_ctrl_ptr = (unsigned int *)(LW_virtual + 0x00003020);
   get_screen_specs(pixel_ctrl_ptr);   // determine X, Y screen size

   // Create virtual memory access to the pixel buffer
   pixel_buffer = (volatile int *) ioremap_nocache(0xC8000000, 0x00040000);
   if (pixel_buffer == 0) {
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

	/* Remove the device from the kernel */
	device_destroy(VGA_class, VGA_dev_no);  // Destroy the device
   cdev_del(VGA_cdev);					// Delete the structure
   class_destroy(VGA_class);        // Remove the class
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
	// Calculate the pixel address and assign the color
   volatile short int *pixel_address = pixel_buffer + (y * 320 + x);
   *pixel_address = color;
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
	char message[16];  // extra byte for NULL terminator
	int msg_length;

	// Format the message "ccc rrr" with the current screen resolution
	msg_length = snprintf(message, sizeof(message), "%03d %03d\n", resolution_x, resolution_y);

	// Return the message to the user
	if (*offset >= msg_length) { 
		return 0;
	}
	if (copy_to_user(buffer, message, msg_length)) {
		return -EFAULT;
	}
	*offset += msg_length;

	return msg_length;
}

static ssize_t VGA_device_write(struct file *filp, const char *buffer, size_t length, loff_t *offset)
{
	char vga_string[VGA_SIZE];
	int x, y, color;
	
	if (length > VGA_SIZE) return -EINVAL; // Command too long
	if (copy_from_user(vga_string, buffer, length)) return -EFAULT;
	vga_string[length] = '\0'; // Ensure null termination

	if (strncmp(vga_string, "clear", 5) == 0) {
		clear_screen();
	} else if (sscanf(vga_string, "pixel %d,%d %d", &x, &y, &color) == 3) {
		if (x >= 0 && x < resolution_x && y >= 0 && y < resolution_y) {
			plot_pixel(x, y, color);
		} else {
			printk(KERN_ERR "/dev/%s: Invalid pixel coordinates\n", VGA_DEV);
			return -EINVAL;
		}
	} else {
		printk(KERN_ERR "/dev/%s: Invalid command\n", VGA_DEV);
		return -EINVAL;
	}

	return length;
}


MODULE_LICENSE("GPL");

module_init(start_video);
module_exit(stop_video);
