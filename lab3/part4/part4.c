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

/* Device files for KEY, SW, LEDR, and HEX */
#define KEY_DEV "/dev/IntelFPGAUP/KEY"
#define SW_DEV "/dev/IntelFPGAUP/SW"
#define LEDR_DEV "/dev/IntelFPGAUP/LEDR"
#define HEX_DEV "/dev/IntelFPGAUP/HEX"
#define SUCCESS 0
#define KEY_BYTES 2
#define SW_BYTES 4
#define KEY_SIZE 3
#define LEDR_SIZE 3
#define HEX_SIZE 16
#define SW_SIZE 3

/* seven segment display codes for decimal digits */
char seg7[10] =	{0b00111111, 0b00000110, 0b01011011, 0b01001111, 0b01100110, 0b01101101, 0b01111101, 0b00000111, 0b01111111, 0b01100111};

/* Device numbers and classes */
static dev_t KEY_dev_no = 0;
static struct cdev *KEY_cdev = NULL;
static struct class *KEY_class = NULL;

static dev_t SW_dev_no = 0;
static struct cdev *SW_cdev = NULL;
static struct class *SW_class = NULL;

static dev_t LEDR_dev_no = 0;
static struct cdev *LEDR_cdev = NULL;
static struct class *LEDR_class = NULL;

static dev_t HEX_dev_no = 0;
static struct cdev *HEX_cdev = NULL;
static struct class *HEX_class = NULL;

/* File operations structures */
static struct file_operations KEY_fops;
static struct file_operations SW_fops;
static struct file_operations LEDR_fops;
static struct file_operations HEX_fops;

/* Virtual addresses for hardware ports */
void *LW_virtual;
volatile int *KEY_ptr;
volatile int *SW_ptr;
volatile int *LEDR_ptr;
volatile int *HEX3_HEX0_ptr;
volatile int *HEX5_HEX4_ptr;

/* Accumulation variable */
static int accumulated_value = 0;
static int total_sum = 0;
/* Function prototypes */
static int __init init_driver(void);
static void __exit stop_driver(void);

static int KEY_device_open(struct inode *inode, struct file *file);
static int KEY_device_release(struct inode *inode, struct file *file);
static ssize_t KEY_device_read(struct file *filp, char *buffer, size_t length, loff_t *offset);
static ssize_t KEY_device_write(struct file *filp, const char *buffer, size_t length, loff_t *offset);

static int SW_device_open(struct inode *inode, struct file *file);
static int SW_device_release(struct inode *inode, struct file *file);
static ssize_t SW_device_read(struct file *filp, char *buffer, size_t length, loff_t *offset);
static ssize_t SW_device_write(struct file *filp, const char *buffer, size_t length, loff_t *offset);

static int LEDR_device_open(struct inode *inode, struct file *file);
static int LEDR_device_release(struct inode *inode, struct file *file);
static ssize_t LEDR_device_write(struct file *filp, const char *buffer, size_t length, loff_t *offset);

static int HEX_device_open(struct inode *inode, struct file *file);
static int HEX_device_release(struct inode *inode, struct file *file);
static ssize_t HEX_device_write(struct file *filp, const char *buffer, size_t length, loff_t *offset);

static struct file_operations KEY_fops = {
   .owner = THIS_MODULE,
   .open = KEY_device_open,
   .release = KEY_device_release,
   .read = KEY_device_read,
   .write = KEY_device_write,
};
static struct file_operations SW_fops = {
   .owner = THIS_MODULE,
   .open = SW_device_open,
   .release = SW_device_release,
   .read = SW_device_read,
   .write = SW_device_write,
};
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

/* Initialize drivers */
static int __init init_driver(void)
{
   int err = 0;

   /* Initialize KEY device */
   err = alloc_chrdev_region(&KEY_dev_no, 0, 1, KEY_DEV);
   if (err < 0) {
      printk(KERN_ERR "/dev/%s: alloc_chrdev_region() failed\n", KEY_DEV);
      return err;
   }
   KEY_cdev = cdev_alloc();
   KEY_cdev->ops = &KEY_fops;
   KEY_cdev->owner = THIS_MODULE;
   err = cdev_add(KEY_cdev, KEY_dev_no, 1);
   if (err < 0) {
      printk(KERN_ERR "/dev/%s: cdev_add() failed\n", KEY_DEV);
      return err;
   }
   KEY_class = class_create(THIS_MODULE, KEY_DEV);
   device_create(KEY_class, NULL, KEY_dev_no, NULL, KEY_DEV);
   printk(KERN_INFO "KEY driver added\n");

   /* Initialize SW device */
   err = alloc_chrdev_region(&SW_dev_no, 0, 1, SW_DEV);
   if (err < 0) {
      printk(KERN_ERR "/dev/%s: alloc_chrdev_region() failed\n", SW_DEV);
      return err;
   }
   SW_cdev = cdev_alloc();
   SW_cdev->ops = &SW_fops;
   SW_cdev->owner = THIS_MODULE;
   err = cdev_add(SW_cdev, SW_dev_no, 1);
   if (err < 0) {
      printk(KERN_ERR "/dev/%s: cdev_add() failed\n", SW_DEV);
      return err;
   }
   SW_class = class_create(THIS_MODULE, SW_DEV);
   device_create(SW_class, NULL, SW_dev_no, NULL, SW_DEV);
   printk(KERN_INFO "SW driver added\n");

   /* Initialize LEDR device */
   err = alloc_chrdev_region(&LEDR_dev_no, 0, 1, LEDR_DEV);
   if (err < 0) {
      printk(KERN_ERR "/dev/%s: alloc_chrdev_region() failed\n", LEDR_DEV);
      return err;
   }
   LEDR_cdev = cdev_alloc();
   LEDR_cdev->ops = &LEDR_fops;
   LEDR_cdev->owner = THIS_MODULE;
   err = cdev_add(LEDR_cdev, LEDR_dev_no, 1);
   if (err < 0) {
      printk(KERN_ERR "/dev/%s: cdev_add() failed\n", LEDR_DEV);
      return err;
   }
   LEDR_class = class_create(THIS_MODULE, LEDR_DEV);
   device_create(LEDR_class, NULL, LEDR_dev_no, NULL, LEDR_DEV);
   printk(KERN_INFO "LEDR driver added\n");

   /* Initialize HEX device */
   err = alloc_chrdev_region(&HEX_dev_no, 0, 1, HEX_DEV);
   if (err < 0) {
      printk(KERN_ERR "/dev/%s: alloc_chrdev_region() failed\n", HEX_DEV);
      return err;
   }
   HEX_cdev = cdev_alloc();
   HEX_cdev->ops = &HEX_fops;
   HEX_cdev->owner = THIS_MODULE;
   err = cdev_add(HEX_cdev, HEX_dev_no, 1);
   if (err < 0) {
      printk(KERN_ERR "/dev/%s: cdev_add() failed\n", HEX_DEV);
      return err;
   }
   HEX_class = class_create(THIS_MODULE, HEX_DEV);
   device_create(HEX_class, NULL, HEX_dev_no, NULL, HEX_DEV);
   printk(KERN_INFO "HEX driver added\n");

   /* Set up virtual addresses */
   LW_virtual = ioremap_nocache(LW_BRIDGE_BASE, LW_BRIDGE_SPAN);
   if (!LW_virtual) {
      printk(KERN_ERR "Failed to map I/O memory\n");
      return -ENOMEM;
   }
   KEY_ptr = LW_virtual + KEY_BASE;
   SW_ptr = LW_virtual + SW_BASE;
   LEDR_ptr = LW_virtual + LEDR_BASE;
   HEX3_HEX0_ptr = LW_virtual + HEX3_HEX0_BASE;
   HEX5_HEX4_ptr = LW_virtual + HEX5_HEX4_BASE;

   return 0;
}

/* Cleanup drivers */
static void __exit stop_driver(void)
{
   iounmap(LW_virtual);

   /* Remove LEDR device */
   device_destroy(LEDR_class, LEDR_dev_no);
   class_destroy(LEDR_class);
   cdev_del(LEDR_cdev);
   unregister_chrdev_region(LEDR_dev_no, 1);
   printk(KERN_INFO "LEDR driver removed\n");

   /* Remove HEX device */
   device_destroy(HEX_class, HEX_dev_no);
   class_destroy(HEX_class);
   cdev_del(HEX_cdev);
   unregister_chrdev_region(HEX_dev_no, 1);
   printk(KERN_INFO "HEX driver removed\n");

   /* Remove SW device */
   device_destroy(SW_class, SW_dev_no);
   class_destroy(SW_class);
   cdev_del(SW_cdev);
   unregister_chrdev_region(SW_dev_no, 1);
   printk(KERN_INFO "SW driver removed\n");

   /* Remove KEY device */
   device_destroy(KEY_class, KEY_dev_no);
   class_destroy(KEY_class);
   cdev_del(KEY_cdev);
   unregister_chrdev_region(KEY_dev_no, 1);
   printk(KERN_INFO "KEY driver removed\n");
}

static int KEY_device_open(struct inode *inode, struct file *file)
{
   return SUCCESS;
}

static int KEY_device_release(struct inode *inode, struct file *file)
{
   return 0;
}

static ssize_t KEY_device_read(struct file *filp, char *buffer, size_t length, loff_t *offset)
{
   int key_data;

   if (*offset == 0) {
      key_data = *(KEY_ptr + 0x0); // Read KEY value
      if (key_data) {
         int sw_data = *(SW_ptr + 0x3); // Capture SW value
         int led_data = sw_data; // Set LEDR value to SW value

         *(LEDR_ptr + 0x0) = led_data;

         accumulated_value += sw_data; // Accumulate SW value

         // Display accumulated value on HEX
         *(HEX3_HEX0_ptr) = accumulated_value & 0xFFFF; // Lower 16 bits
         *(HEX5_HEX4_ptr) = (accumulated_value >> 16) & 0xFFFF; // Upper 16 bits
      }
      *offset += KEY_BYTES;
      return KEY_BYTES;
   }
   return 0;
}

static ssize_t KEY_device_write(struct file *filp, const char *buffer, size_t length, loff_t *offset)
{
   char key_string[KEY_SIZE + 1];
	size_t bytes;

	if (length > KEY_SIZE) {
		bytes = KEY_SIZE;
	} else {
		bytes = length;
	}
	if (copy_from_user(key_string, buffer, bytes) != 0) {
      printk(KERN_ERR "/dev/%s: copy_from_user unsuccessful\n", KEY_DEV);
      return -EFAULT; // Return error if copy failed
   }
	key_string[bytes] = '\0'; // Ensure null termination

	// Check for valid usage command
	if(strcmp(key_string, "--") == 0) {
		printk(KERN_INFO "/dev/%s: Usage command '--' received\n", KEY_DEV);
	} else {
      printk(KERN_ERR "/dev/%s: Invalid command, only '--' is supported\n", KEY_DEV);
      return -EINVAL; // Invalid argument error for unsupported command
   }

   return bytes; // Return number of bytes written
}

static int SW_device_open(struct inode *inode, struct file *file)
{
   return SUCCESS;
}

static int SW_device_release(struct inode *inode, struct file *file)
{
   return 0;
}

static ssize_t SW_device_read(struct file *filp, char *buffer, size_t length, loff_t *offset)
{
   int SW_data;
	char themessage[SW_BYTES + 1];				// extra byte is for a NULL terminator
  	size_t bytes;

	bytes = SW_BYTES - (*offset);					// has the SW data been sent yet?
	if (bytes)
	{
		SW_data = *(SW_ptr); 							// read the SW port data register
		sprintf(themessage, "%03X\n", SW_data);	// put data into the message
		if (copy_to_user (buffer, themessage, bytes) != 0)
			printk (KERN_ERR "/dev/%s: copy_to_user unsuccessful\n", SW_DEV);
	}
	(*offset) = bytes;								// keep track of number of bytes sent to the user
	return bytes;
}

static ssize_t SW_device_write(struct file *filp, const char *buffer, size_t length, loff_t *offset)
{
   char SW_string[SW_SIZE + 1];	// extra byte is for a NULL terminator
	size_t bytes;
	bytes = length;

	if (bytes > SW_SIZE)	// can copy all at once, or not?
		bytes = SW_SIZE;
	if (copy_from_user (SW_string, buffer, bytes) != 0)
		printk (KERN_ERR "/dev/%s: copy_from_user unsuccessful\n", SW_DEV);
	SW_string[bytes] = '\0';	// NULL terminate
	*offset += bytes;	// keep track of how much was copied

	if (SW_string[0] == '-')
	{
		printk (KERN_ERR "Intel FPGA sample device driver\n");
		printk (KERN_ERR "Returns: HHH, where 0 <= H <= F\n");
	}
	return length;
}

static int LEDR_device_open(struct inode *inode, struct file *file)
{
   return SUCCESS;
}

static int LEDR_device_release(struct inode *inode, struct file *file)
{
   return 0;
}

static ssize_t LEDR_device_write(struct file *filp, const char *buffer, size_t length, loff_t *offset)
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

static int HEX_device_open(struct inode *inode, struct file *file)
{
   return SUCCESS;
}

static int HEX_device_release(struct inode *inode, struct file *file)
{
   return 0;
}

static ssize_t HEX_device_write(struct file *filp, const char *buffer, size_t length, loff_t *offset)
{
   char HEX_string[HEX_SIZE + 1];  // extra byte for NULL terminator
   unsigned d5, d4, d3, d2, d1, d0;
   unsigned H4, H8;
   size_t bytes;
   int i, help = 0, raw = 0, error = 0;

   // Limit the length of the input to HEX_SIZE
   bytes = length < HEX_SIZE ? length : HEX_SIZE;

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

MODULE_LICENSE("GPL");
module_init(init_driver);
module_exit(stop_driver);
