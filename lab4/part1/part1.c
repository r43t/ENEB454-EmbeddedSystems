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

static volatile unsigned int *timer_ptr;
static struct timer_list stopwatch_timer;

static volatile int minutes = 59;
static volatile int seconds = 59;
static volatile int hundredths = 99;
static volatile int time_running = 1; // 1 for running, 0 for stopped

static dev_t dev_num;
static struct cdev stopwatch_cdev;
static struct class *stopwatch_class;

static ssize_t stopwatch_read(struct file *filp, char *buffer, size_t length, loff_t *offset);
static int stopwatch_open(struct inode *inode, struct file *file);
static int stopwatch_release(struct inode *inode, struct file *file);
static void stopwatch_timer_callback(unsigned long data);

static struct file_operations stopwatch_fops = {
   .owner = THIS_MODULE,
   .read = stopwatch_read,
   .open = stopwatch_open,
   .release = stopwatch_release
};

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

   // Allocate a device number dynamically
   ret = alloc_chrdev_region(&dev_num, 0, 1, DEV_NAME);
   if (ret) {
      printk(KERN_ERR "Failed to allocate device number\n");
      return ret;
   }

   // Initialize the cdev structure
   cdev_init(&stopwatch_cdev, &stopwatch_fops);
   stopwatch_cdev.owner = THIS_MODULE;

   // Add the character device to the system
   ret = cdev_add(&stopwatch_cdev, dev_num, 1);
   if (ret) {
      printk(KERN_ERR "Failed to add cdev\n");
      unregister_chrdev_region(dev_num, 1);
      return ret;
   }

   // Create a device class and device
   stopwatch_class = class_create(THIS_MODULE, DEV_NAME);
   if (IS_ERR(stopwatch_class)) {
      printk(KERN_ERR "Failed to create device class\n");
      cdev_del(&stopwatch_cdev);
      unregister_chrdev_region(dev_num, 1);
      return PTR_ERR(stopwatch_class);
   }

   device_create(stopwatch_class, NULL, dev_num, NULL, DEV_NAME);

   // Map FPGA Timer0 memory region
   timer_ptr = ioremap_nocache(FPGA_TIMER_BASE, 0x20);
   if (!timer_ptr) {
      printk(KERN_ERR "Failed to map FPGA Timer\n");
      return -EIO;
   }

   // Initialize the FPGA timer and start counting
   init_timer_fpga();

   // Initialize the kernel timer
   init_timer(&stopwatch_timer);
   stopwatch_timer.function = stopwatch_timer_callback;
   stopwatch_timer.expires = jiffies + msecs_to_jiffies(10); // Start the timer
   add_timer(&stopwatch_timer);

   printk(KERN_INFO "/dev/stopwatch registered and running\n");
   return SUCCESS;
}

static void __exit exit_stopwatch(void) {
   // Disable the timer
   iowrite32(0x0, timer_ptr + TIMER_CONTROL);

   // Unmap FPGA Timer0 memory region
   iounmap(timer_ptr);

   // Remove the timer
   del_timer(&stopwatch_timer);

   // Destroy the device and class
   device_destroy(stopwatch_class, dev_num);
   class_destroy(stopwatch_class);
   cdev_del(&stopwatch_cdev);
   unregister_chrdev_region(dev_num, 1);

   printk(KERN_INFO "/dev/stopwatch unregistered\n");
}

static ssize_t stopwatch_read(struct file *filp, char *buffer, size_t length, loff_t *offset) {
   char msg[10];
   int msg_len;

   if (!time_running) {
      snprintf(msg, sizeof(msg), "00:00:00\n");
   } else {
      snprintf(msg, sizeof(msg), "%02d:%02d:%02d\n", minutes, seconds, hundredths);
   }

   msg_len = strlen(msg);
   if (*offset >= msg_len)
      return 0;  // EOF

   if (copy_to_user(buffer, msg, msg_len)) {
      return -EFAULT;
   }

   *offset += msg_len;
   return msg_len;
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
