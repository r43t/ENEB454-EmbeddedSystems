#include <linux/module.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/uaccess.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/timer.h>
#include <linux/io.h>
#include "address_map_arm.h"

#define SUCCESS 0
#define DEV_NAME "stopwatch"
#define FPGA_TIMER_BASE 0xFF202000
#define TIMER_CONTROL 0x4
#define TIMER_STATUS 0x0
#define TIMER_START_L 0x2
#define TIMER_START_H 0x3
#define DEVICE_COUNT 1

static volatile unsigned int *timer_ptr;
static struct timer_list stopwatch_timer;

static volatile int minutes = 59;
static volatile int seconds = 59;
static volatile int hundredths = 99;
static volatile int time_running = 1; // 1 for running, 0 for stopped

static ssize_t stopwatch_read(struct file *filp, char *buffer, size_t length, loff_t *offset);
static ssize_t stopwatch_write(struct file *filp, const char *buffer, size_t length, loff_t *offset);
static int stopwatch_open(struct inode *inode, struct file *file);
static int stopwatch_release(struct inode *inode, struct file *file);
static void stopwatch_timer_callback(unsigned long data);

static struct file_operations stopwatch_fops = {
   .owner = THIS_MODULE,
   .read = stopwatch_read,
   .write = stopwatch_write,
   .open = stopwatch_open,
   .release = stopwatch_release
};

static dev_t dev_num; // Device number
static struct cdev stopwatch_cdev; // Character device structure

void init_timer_fpga(void) {
   // Set the timer initial value for 10ms (100MHz clock)
   iowrite32(1000000 & 0xFFFF, timer_ptr + TIMER_START_L); // Lower 16 bits
   iowrite32((1000000 >> 16) & 0xFFFF, timer_ptr + TIMER_START_H); // Upper 16 bits

   // Enable timer and continuous mode
   iowrite32(0x1 | 0x2, timer_ptr + TIMER_CONTROL); // Start and Continuous
}

static void stopwatch_timer_callback(unsigned long data) {
   if (time_running) {
      if (hundredths > 0) {
         hundredths--;
      } else if (seconds > 0) {
         hundredths = 99;
         seconds--;
      } else if (minutes > 0) {
         seconds = 59;
         hundredths = 99;
         minutes--;
      } else {
         time_running = 0; // Stop when it reaches 00:00:00
      }

      // Restart the timer for the next interval (10ms)
      mod_timer(&stopwatch_timer, jiffies + msecs_to_jiffies(10));
   }
}

static int __init init_stopwatch(void) {
   int ret;

   // Map FPGA Timer0 memory region
   timer_ptr = ioremap_nocache(FPGA_TIMER_BASE, 0x20);
   if (!timer_ptr) {
      printk(KERN_ERR "Failed to map FPGA Timer\n");
      return -EIO;
   }

   // Allocate device number
   ret = alloc_chrdev_region(&dev_num, 0, DEVICE_COUNT, DEV_NAME);
   if (ret) {
      printk(KERN_ERR "Unable to allocate device number\n");
      return ret;
   }

   // Initialize and add cdev
   cdev_init(&stopwatch_cdev, &stopwatch_fops);
   stopwatch_cdev.owner = THIS_MODULE;
   ret = cdev_add(&stopwatch_cdev, dev_num, DEVICE_COUNT);
   if (ret) {
      printk(KERN_ERR "Unable to add cdev\n");
      unregister_chrdev_region(dev_num, DEVICE_COUNT);
      return ret;
   }

   // Initialize the FPGA timer and start counting
   init_timer_fpga();

   // Initialize the kernel timer
   init_timer(&stopwatch_timer);
   stopwatch_timer.function = stopwatch_timer_callback;
   stopwatch_timer.expires = jiffies + msecs_to_jiffies(10); // Start the timer
   add_timer(&stopwatch_timer);

   printk(KERN_INFO "/dev/%s registered and running\n", DEV_NAME);
   return SUCCESS;
}

static void __exit exit_stopwatch(void) {
   // Disable the timer
   iowrite32(0x0, timer_ptr + TIMER_CONTROL);

   // Unmap FPGA Timer0 memory region
   iounmap(timer_ptr);

   // Remove the cdev
   cdev_del(&stopwatch_cdev);
   unregister_chrdev_region(dev_num, DEVICE_COUNT);

   // Remove the timer
   del_timer(&stopwatch_timer);

   printk(KERN_INFO "/dev/%s unregistered\n", DEV_NAME);
}

static ssize_t stopwatch_read(struct file *filp, char *buffer, size_t length, loff_t *offset) {
    char msg[10];
    int msg_len;

    // Format the time to be displayed
    snprintf(msg, sizeof(msg), "%02d:%02d:%02d\n", minutes, seconds, hundredths);

    msg_len = strlen(msg);
    if (*offset >= msg_len)
        return 0;  // EOF

    if (copy_to_user(buffer, msg, msg_len)) {
        return -EFAULT;
    }

    *offset += msg_len;
    return msg_len;
}

static ssize_t stopwatch_write(struct file *filp, const char *buffer, size_t length, loff_t *offset) {
   char command[16];
   int new_minutes, new_seconds, new_hundredths;

   // Limit length to prevent overflow
   if (length > sizeof(command) - 1)
      length = sizeof(command) - 1;

   // Copy command from user space
   if (copy_from_user(command, buffer, length)) {
      return -EFAULT;
   }
   command[length] = '\0'; // Null-terminate the command string

   // Remove trailing newline or carriage return characters
   char *newline = strchr(command, '\n');
   if (newline) {
      *newline = '\0'; // Replace newline with null terminator
   }

   char *carriage_return = strchr(command, '\r');
   if (carriage_return) {
      *carriage_return = '\0'; // Remove carriage return if present
   }

   // Debugging output
   printk(KERN_INFO "Received command: '%s'\n", command);

   // Handle commands
   if (strncmp(command, "stop", 4) == 0) {
      time_running = 0; // Pause the stopwatch
      printk(KERN_INFO "Stopwatch paused\n");
      return length; // Immediately return after stopping
   } else if (strncmp(command, "run", 3) == 0) {
      time_running = 1; // Resume the stopwatch
      printk(KERN_INFO "Stopwatch resumed\n");

      // Restart the timer if it was paused
      if (!timer_pending(&stopwatch_timer)) {
         mod_timer(&stopwatch_timer, jiffies + msecs_to_jiffies(10));
      }
   } else if (sscanf(command, "%2d:%2d:%2d", &new_minutes, &new_seconds, &new_hundredths) == 3) {
      // Validate new time
      if (new_minutes >= 0 && new_minutes <= 59 &&
         new_seconds >= 0 && new_seconds <= 59 &&
         new_hundredths >= 0 && new_hundredths <= 99) {
         // Set the new time
         minutes = new_minutes;
         seconds = new_seconds;
         hundredths = new_hundredths;
         time_running = 1; // Start running the stopwatch after setting time
         printk(KERN_INFO "Stopwatch time set to %02d:%02d:%02d\n", minutes, seconds, hundredths);

         // Restart the timer
         mod_timer(&stopwatch_timer, jiffies + msecs_to_jiffies(10));
      } else {
         printk(KERN_WARNING "Invalid time set: %02d:%02d:%02d\n", new_minutes, new_seconds, new_hundredths);
      }
   }

   return length; // Return the number of bytes written
}

static int stopwatch_open(struct inode *inode, struct file *file) {
   return SUCCESS;
}

static int stopwatch_release(struct inode *inode, struct file *file) {
   return 0;
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("DE1-SoC Stopwatch Driver");
MODULE_DESCRIPTION("A simple stopwatch driver for the DE1-SoC using FPGA Timer0");

module_init(init_stopwatch);
module_exit(exit_stopwatch);
