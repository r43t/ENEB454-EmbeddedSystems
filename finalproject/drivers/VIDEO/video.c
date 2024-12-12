#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/errno.h>
#include <asm/io.h>
#include <asm/uaccess.h>
#include <linux/slab.h>
#include <linux/interrupt.h>

#include <stdbool.h>
#include "address_map_arm.h"

#define SUCCESS 0
#define VGA_DEV "video"
#define VGA_BYTES 2		// number of bytes returned when read
#define VGA_SIZE 128		// used for writing commands
#define MSG_SIZE 16     // used to write strings onto screen
#define STATUS_REG 0xFF20302C
#define BUFFER_REG 0xFF203020
#define STATUS_REGISTER_OFFSET 0x0000000C
#define CHAR_CTRL_BASE 0xFF203030
#define FPGA_CHAR_BASE 0xC9000000
#define CHAR_COLS 80
#define CHAR_ROWS 60

// Global Variables needed to use pixel buffer, character buffer
void *LW_virtual;					// used to access FPGA light-weight bridge
volatile int * pixel_ctrl_ptr;	// virtual address of pixel buffer controller
int pixel_buffer;	            // used for virtual address of pixel buffer
volatile int * char_ctrl_ptr;
volatile uint8_t * char_buffer; // volatile uint8_t char buffer;
int resolution_x, resolution_y;	// VGA screen size

// Data Structures for VGA device driver
static dev_t VGA_dev_no = 0;
static struct cdev *VGA_cdev = NULL;
static struct class *VGA_class = NULL;
// Function Prototypes for Character Device Driver
static int VGA_device_open (struct inode *, struct file *);
static int VGA_device_release (struct inode *, struct file *);
static ssize_t VGA_device_read (struct file *, char *, size_t, loff_t *);
static ssize_t VGA_device_write(struct file *, const char *, size_t, loff_t *);
// Function Prototypes for User Programs
void plot_pixel(int x, int y, short int color);
void get_screen_specs (volatile int * pixel_ctrl_ptr);
void clear_screen(void);
void draw_line(int x1, int y1, int x2, int y2, short int color);
void sync_vga(volatile int *pixel_ctrl_ptr);
void draw_box(int x1, int y1, int x2, int y2, short int color);
void erase(void);
void text(int x, int y, char *msg);
void draw_ball(int x_center, int y_center, int diameter, short int color);

static struct file_operations VGA_fops = {
	.owner = THIS_MODULE,
	.read = VGA_device_read,
	.write = VGA_device_write,
	.open = VGA_device_open,
	.release = VGA_device_release
};

/* Code to initialize video driver */
static int __init start_video(void)
{
	int err = 0;

	/* Generate a device number. Get one minor number (0) */
	err = alloc_chrdev_region(&VGA_dev_no, 0, 1, VGA_DEV);
	if (err < 0) {
		printk(KERN_ERR "/dev/%s: alloc_chrdev_region() failed\n", VGA_DEV);
		return err;
	}

	// Allocate and initialize the char device
	VGA_cdev = cdev_alloc();
	if (!VGA_cdev) {
		printk(KERN_ERR "/dev/%s: cdev_alloc() failed\n", VGA_DEV);
		unregister_chrdev_region(VGA_dev_no, 1);
		return -ENOMEM;
	}
	VGA_cdev->ops = &VGA_fops;
	VGA_cdev->owner = THIS_MODULE;

	// Add the character device to the kernel
	err = cdev_add(VGA_cdev, VGA_dev_no, 1);
	if (err < 0) {
		printk(KERN_ERR "/dev/%s: cdev_add() failed\n", VGA_DEV);
		cdev_del(VGA_cdev);
		unregister_chrdev_region(VGA_dev_no, 1);
		return err;
	}

	// Add the class to the kernel
	VGA_class = class_create(THIS_MODULE, VGA_DEV);
	device_create(VGA_class, NULL, VGA_dev_no, NULL, VGA_DEV);

	// Generate a virtual address for the FPGA lightweight bridge
	LW_virtual = ioremap_nocache(LW_BRIDGE_BASE, LW_BRIDGE_SPAN);
	if (!LW_virtual) {
		printk(KERN_ERR "Error: ioremap_nocache returned NULL for LW_virtual\n");
		cdev_del(VGA_cdev);
		unregister_chrdev_region(VGA_dev_no, 1);
		device_destroy(VGA_class, VGA_dev_no);
		class_destroy(VGA_class);
	}
	// Create virtual memory access to the pixel buffer controller
	pixel_ctrl_ptr = (unsigned int *)(LW_virtual + PIXEL_BUF_CTRL_BASE);
	get_screen_specs(pixel_ctrl_ptr);  // Determine X, Y screen size

	// Create virtual memory access to the pixel buffer
	pixel_buffer = (int)ioremap_nocache(FPGA_ONCHIP_BASE, FPGA_ONCHIP_SPAN);
	if (pixel_buffer == 0) {
		printk(KERN_ERR "Error: ioremap_nocache returned NULL for pixel_buffer\n");
		iounmap(LW_virtual);
		cdev_del(VGA_cdev);
		unregister_chrdev_region(VGA_dev_no, 1);
		device_destroy(VGA_class, VGA_dev_no);
		class_destroy(VGA_class);
	}
   // Create virtual memory access to character buffer and controller
   char_ctrl_ptr = (volatile int *)ioremap_nocache(CHAR_CTRL_BASE, 0x4);
   char_buffer = (uint8_t *)ioremap_nocache(FPGA_CHAR_BASE, CHAR_COLS * CHAR_ROWS);
   if(!char_buffer || !char_ctrl_ptr) {
      printk(KERN_ERR "Failed to map character buffer memory\n");
   }

	// Erase the pixel buffer and char buffer
	clear_screen(); erase();
	printk(KERN_INFO "VGA driver successfully added and initialized\n");
	return 0;
}
/* Remove the character device drivers */
static void __exit stop_video(void)
{
   if(char_buffer) {
      iounmap(char_buffer);
   }
   if(char_ctrl_ptr) {
      iounmap(char_ctrl_ptr);
   }
   // Unmap pixel buffer and LW virtual memory (reverse order of mapping)
   if(pixel_buffer) {
       iounmap((void *)pixel_buffer);
   }
   if(LW_virtual) {
       iounmap(LW_virtual);
   }
   // Remove device and class if they were created
   if (VGA_class) {
       device_destroy(VGA_class, VGA_dev_no);  // Destroy the device
       class_destroy(VGA_class);               // Remove the class
   }
   // Delete the character device structure if it was allocated
   if (VGA_cdev) {
       cdev_del(VGA_cdev);
   }
   // Unregister the device number
   unregister_chrdev_region(VGA_dev_no, 1);
   printk(KERN_INFO "VGA driver removed\n");
}
/* Get the screen dimensions from the pixel buffer */
void get_screen_specs (volatile int * pixel_ctrl_ptr) 
{
	int resolution = *(pixel_ctrl_ptr + 2);  // Assuming pixel_ctrl_ptr + 2 has resolution info
   resolution_x = resolution & 0xFFFF;
   resolution_y = (resolution >> 16) & 0xFFFF;

   printk(KERN_INFO "get_screen_specs: Resolution_x=%d, Resolution_y=%d\n", resolution_x, resolution_y);
}
/* Function to sync driver with VGA controller */
void sync_vga(volatile int *pixel_ctrl_ptr) 
{
   // Write 1 to Buffer register (assume pixel_ctrl_ptr points to the controller base)
   *(pixel_ctrl_ptr) = 1;

   // Loop for S bit in Status register
   while (*(pixel_ctrl_ptr + (STATUS_REGISTER_OFFSET / sizeof(int))) & 1) {
      // Wait until S becomes 0
   }
   // Finish statement
   printk(KERN_INFO "Synchronized with VGA controller\n");
}
/* Clear the screen */
void clear_screen() 
{
	int x, y;
   for (x = 0; x < resolution_x; x++) {
      for (y = 0; y < resolution_y; y++) {
         plot_pixel(x, y, 0); // Black color
      }
   }
}
/* Function to erase characters on screen */
void erase(void) {
   int x, y;
   
   // Clear the entire character buffer with spaces (ASCII 0x20)
   for (x = 0; x < CHAR_COLS; x++) {
      for (y = 0; y < CHAR_ROWS; y++) {
         char_buffer[(y << 7) + x] = 0x20;
      }
   }

   *char_ctrl_ptr = 1;     // Signal buffer update
   printk(KERN_INFO "Character buffer erased\n");
}
/* Function to write a string at (x,y) */
void text(int x, int y, char *msg) {
   int offset, i;
   // Boundary Checks
   if (x < 0 || x >= CHAR_COLS || y < 0 || y >= CHAR_ROWS) {
      printk(KERN_ERR "Coordinates for text out of bounds: (%d, %d)\n", x, y);
      return;
   }
   offset = (y << 7) + x;  // offset from (x, y) position
   i = 0;

   while (msg[i] != '\0') {
      char_buffer[offset + i] = (uint8_t)msg[i];  // Write each character to char_buffer
      i++;
   }
   *char_ctrl_ptr = 1;
}
// Function to plot a pixel at (x, y) with color
void plot_pixel(int x, int y, short int color)
{  
   // Adjusting bounds check to include 0
   if (x >= 0 && x < resolution_x && y >= 0 && y < resolution_y) {
      volatile short int * pixel_address = (volatile short int *)(pixel_buffer + (y << 10) + (x << 1));
      *pixel_address = color;
   } else {
      printk(KERN_ERR "Error. Coordinates are out of bounds: (%d, %d)", x, y);
   }
}
/* Function to draw box */
void draw_box(int x1, int y1, int x2, int y2, short int color) {
   int min_x, min_y, max_x, max_y, i, j;

   // Calculate the min and max bounds from the provided coordinates
   min_x = (x1 < x2) ? x1 : x2;
   max_x = (x1 > x2) ? x1 : x2;
   min_y = (y1 < y2) ? y1 : y2;
   max_y = (y1 > y2) ? y1 : y2;

   // Ensure the box is within screen resolution
   if (min_x >= 0 && min_y >= 0 && max_x < resolution_x && max_y < resolution_y) {
      // Loop to plot the box
      for (j = min_y; j <= max_y; j++) {
         for (i = min_x; i <= max_x; i++) {
            plot_pixel(i, j, color);
         }
      }
   }
}
// Function to draw a circle using center point and diameter
void draw_ball(int x_center, int y_center, int diameter, short int color)
{
   int radius = diameter / 2;  // Calculate the radius from the diameter
   int x, y;

   // Ensure the ball is within screen resolution
   if (x_center >= radius && y_center >= radius && 
      x_center + radius < resolution_x && 
      y_center + radius < resolution_y) {
      
      // Loop over the bounding box of the circle
      for (y = -radius; y <= radius; y++) {
         for (x = -radius; x <= radius; x++) {
            // Check if the current point is within the circle
            if (x * x + y * y <= radius * radius) {
               plot_pixel(x_center + x, y_center + y, color);
            }
         }
      }
   }
}
// Function to draw line between two points
void draw_line(int x1, int y1, int x2, int y2, short int color) {
   int delta_x, delta_y, err, y_step, x, y, temp;
   bool is_steep;
   is_steep = (abs(y2 - y1) > abs(x2 - x1));

   // Swap coordinates if the line is steep
   if (is_steep) {
      temp = x1; x1 = y1; y1 = temp;
      temp = x2; x2 = y2; y2 = temp;
   }
   // Making sure that x1 < x2
   if (x1 > x2) {
      temp = x1; x1 = x2; x2 = temp;
      temp = y1; y1 = y2; y2 = temp;
   }

   delta_x = x2 - x1; delta_y = abs(y2 - y1);   // delta variables initialized
   err = delta_x / 2;               // calculate error variable
   y_step = (y1 < y2) ? 1 : -1;
   y = y1;

   for (x = x1; x <= x2; x++) {
      if (is_steep) {
         plot_pixel(y, x, color);  // If the line is steep, swap x and y for plotting
      } else {
         plot_pixel(x, y, color);  // If not, plot normally
      }
      err -= delta_y;
      if (err < 0) {
         y += y_step;
         err += delta_x;
      }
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
/* Called when process reads the VGA driver */
static ssize_t VGA_device_read(struct file *filp, char *buffer, size_t length, loff_t *offset)
{
	char vga_string[16];
	int bytes;

	// Prepare the screen resolution information
	bytes = snprintf(vga_string, sizeof(vga_string), "%d %d\n", resolution_x, resolution_y);

	// Only return the resolution on the first read
	if (*offset > 0) {
		return 0;  // EOF
	}

	if (copy_to_user(buffer, vga_string, bytes) != 0) {
		printk(KERN_ERR "Failed to copy resolution to user space\n");
		return -EFAULT;
	}

	*offset += bytes;
	return bytes;
}
/* Called when process writes to the device driver */
static ssize_t VGA_device_write(struct file *filp, const char *buffer, size_t length, loff_t *offset) {
   char vga_string[VGA_SIZE], msg[MSG_SIZE];
   int x1, x2, y1, y2, diam; 
   short int color;

   if (length > VGA_SIZE - 1) {
      printk(KERN_ERR "Command too long\n");
      return -EINVAL;
   }

   if (copy_from_user(vga_string, buffer, length) != 0) {
      printk(KERN_ERR "Error copying from user space\n");
      return -EFAULT;
   }

   vga_string[length] = '\0';  // Null-terminate the string

   printk(KERN_INFO "Command received: %s\n", vga_string);

   // Check for "clear" command
   if (strncmp(vga_string, "clear", 5) == 0) {
      clear_screen();  
      printk(KERN_INFO "Screen cleared\n");
   }
   // Check for "pixel" command
   else if (sscanf(vga_string, "pixel %d,%d %hx", &x1, &y1, &color) == 3) {
      printk(KERN_INFO "Parsed pixel command: x=%d, y=%d, color=0x%04x\n", x1, y1, color);
      plot_pixel(x1, y1, color); 
   }
   // Check for "line" command
   else if (sscanf(vga_string, "line %d,%d %d,%d %hx", &x1, &y1, &x2, &y2, &color) == 5) {
      printk(KERN_INFO "Parsed line command: x1=%d, y1=%d, x2=%d, y2=%d, color=0x%04x\n", x1, y1, x2, y2, color);
      draw_line(x1, y1, x2, y2, color); 
   }
   // Check for "sync" command
   else if (strncmp(vga_string, "sync", 4) == 0) {
      sync_vga(pixel_ctrl_ptr);
      printk(KERN_INFO "VGA sync complete\n");
   }
   // Check for "box" command
   else if (sscanf(vga_string, "box %d,%d %d,%d %hx", &x1, &y1, &x2, &y2, &color) == 5) {
      draw_box(x1, y1, x2, y2, color); // Pass the two corners and color to draw_box
      printk(KERN_INFO "Box drawn from (%d, %d) to (%d, %d) with color 0x%x\n", x1, y1, x2, y2, color);
   }
   // Check for "erase" command
   else if (strncmp(vga_string, "erase", 5) == 0) {
      erase();
      printk(KERN_INFO "Screen erased\n");
   }
   // Check for "text" command
   else if (sscanf(vga_string, "text %d,%d %s", &x1, &y1, msg) == 3) {
      printk(KERN_INFO "Parsed text command: x=%d, y=%d, string=%s\n", x1, y1, msg);
      text(x1, y1, msg);
   }
   // Check for "ball" command
   else if (sscanf(vga_string, "ball %d,%d %d %hx", &x1, &y1, &diam, &color) == 4) {
      printk(KERN_INFO "%d pixel ball drawn at (%d, %d) with color 0x%x\n", diam, x1, y1, color);
      draw_ball(x1, y1, diam, color); 
   }
   else {
      printk(KERN_ERR "Invalid command: %s\n", vga_string);
      return -EINVAL;  
   }

   return length; 
}

MODULE_LICENSE("GPL");

module_init(start_video);
module_exit(stop_video);
