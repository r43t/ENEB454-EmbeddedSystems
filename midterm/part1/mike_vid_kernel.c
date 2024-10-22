#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/io.h>
#include <linux/device.h>
#include <linux/string.h>
#include <linux/slab.h>

#include "address_map_arm.h"
#include "interrupt_ID.h"

// Screen resolution
#define VIRTUAL_RES_X 320 
#define VIRTUAL_RES_Y 240

volatile int *lw_bridge_base;

// Device variables
static dev_t dev_num;
static struct cdev video_cdev;
static struct class *cl;

// Function prototypes
static int device_open(struct inode *, struct file *);
static int device_release(struct inode *, struct file *);
static ssize_t device_read(struct file *, char *, size_t, loff_t *);
static ssize_t device_write(struct file *, const char *, size_t, loff_t *);
static void get_screen_specs(volatile int *);
static void clear_screen(void);
static void plot_pixel(int x, int y, short int color);
static int map_y_coordinate(int y);

// File operations structure
static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = device_open,
    .release = device_release,
    .read = device_read,
    .write = device_write,
};

// Memory-mapped I/O base pointer
volatile int *pixel_ctrl_ptr;
int resolution_x, resolution_y;
void *pixel_buffer;

// Device open
static int device_open(struct inode *inode, struct file *file) {
    pixel_ctrl_ptr = ioremap(LW_BRIDGE_BASE + PIXEL_BUF_CTRL_BASE, LW_BRIDGE_SPAN);
    if (!pixel_ctrl_ptr) {
        printk(KERN_ERR "Error mapping pixel buffer control\n");
        return -ENOMEM;
    }
    get_screen_specs(pixel_ctrl_ptr);
    return 0;
}

// Device release
static int device_release(struct inode *inode, struct file *file) {
    iounmap(pixel_ctrl_ptr);
    return 0;
}

// Get screen specs
void get_screen_specs(volatile int *pixel_ctrl_ptr) {
    int resolution = *(pixel_ctrl_ptr + 2);  // Assuming pixel_ctrl_ptr + 2 has resolution info
    resolution_x = resolution & 0xFFFF;
    resolution_y = (resolution >> 16) & 0xFFFF;

    printk(KERN_INFO "get_screen_specs: Resolution_x=%d, Resolution_y=%d\n", resolution_x, resolution_y);
}

// Clear screen function
void clear_screen() {
    int x, y;
    for (y = 0; y < resolution_y; y++) {
        for (x = 0; x < resolution_x; x++) {
            volatile short int *pixel_ptr = (volatile short int *)(pixel_buffer + (y * resolution_x + x) * sizeof(short int));
            *pixel_ptr = 0;
        }
    }
}

static int map_y_coordinate(int y) {
    // Divide the screen into 4 quadrants
    int quadrant = y / (VIRTUAL_RES_Y / 4);
    int y_within_quadrant = y % (VIRTUAL_RES_Y / 4);
    
    switch (quadrant) {
        case 0: // Top quadrant
            return y;
        case 1: // Second quadrant
            return VIRTUAL_RES_Y - 1 - y;
        case 2: // Third quadrant
            return y;
        case 3: // Bottom quadrant
            return VIRTUAL_RES_Y - 1 - y;
        default:
            return y; // Shouldn't happen, but just in case
    }
}


// Plot pixel function with debug print statements
void plot_pixel(int x, int y, short int color) {
    int actual_x, actual_y;
    volatile short int *pixel_ptr;

    if (x < 0 || x >= VIRTUAL_RES_X || y < 0 || y >= VIRTUAL_RES_Y) {
        printk(KERN_ERR "plot_pixel: Coordinates out of bounds: x=%d, y=%d\n", x, y);
        return;
    }

    // Map x coordinate (seems to be working fine)
    actual_x = x;

    // Map y coordinate using the new mapping function
    actual_y = map_y_coordinate(y);

    // Debug information to check the mapping
    printk(KERN_INFO "plot_pixel: x=%d, y=%d, actual_x=%d, actual_y=%d, color=0x%04x\n", 
           x, y, actual_x, actual_y, color);

    // Address calculation for the actual resolution
    pixel_ptr = (volatile short int *)(pixel_buffer + (actual_y * resolution_x + actual_x) * sizeof(short int));
    *pixel_ptr = color;
}

// Device read (e.g., returning screen resolution)
static ssize_t device_read(struct file *filp, char *buffer, size_t length, loff_t *offset) {
    char resolution_str[32];
    snprintf(resolution_str, sizeof(resolution_str), "%d %d\n", VIRTUAL_RES_X, VIRTUAL_RES_Y);
    return simple_read_from_buffer(buffer, length, offset, resolution_str, strlen(resolution_str));
}

// Device write (handling user commands)
static ssize_t device_write(struct file *filp, const char __user *buffer, size_t length, loff_t *offset) {
    char command[64];
    char *token, *str, *tofree;
    int x, y;
    unsigned long color;
    int ret;

    if (length >= sizeof(command))
        return -EINVAL;

    if (copy_from_user(command, buffer, length)) {
        return -EFAULT;
    }
    command[length] = '\0';  // Ensure null-termination

    str = tofree = kstrdup(command, GFP_KERNEL);
    if (!str)
        return -ENOMEM;

    token = strsep(&str, " ");
    if (!token) {
        kfree(tofree);
        return -EINVAL;
    }

    if (strcmp(token, "clear") == 0) {
        clear_screen();
    } else if (strcmp(token, "pixel") == 0) {
        token = strsep(&str, " ");
        if (!token) {
            kfree(tofree);
            return -EINVAL;
        }
        ret = kstrtoint(token, 10, &x);
        if (ret) {
            kfree(tofree);
            return ret;
        }

        token = strsep(&str, " ");
        if (!token) {
            kfree(tofree);
            return -EINVAL;
        }
        ret = kstrtoint(token, 10, &y);
        if (ret) {
            kfree(tofree);
            return ret;
        }

        token = strsep(&str, " ");
        if (!token) {
            kfree(tofree);
            return -EINVAL;
        }
        ret = kstrtoul(token, 16, &color);
        if (ret) {
            kfree(tofree);
            return ret;
        }

        plot_pixel(x, y, (short int)color);
    }

    kfree(tofree);
    return length;
}

static int __init video_init(void) {
    int ret;

    printk(KERN_INFO "Video init: Starting initialization\n");

    // Allocate a device number
    ret = alloc_chrdev_region(&dev_num, 0, 1, "video");
    if (ret < 0) {
        printk(KERN_ERR "Video init: Failed to allocate device number\n");
        return ret;
    }

    // Initialize the cdev structure and add it to the kernel
    cdev_init(&video_cdev, &fops);
    ret = cdev_add(&video_cdev, dev_num, 1);
    if (ret < 0) {
        printk(KERN_ERR "Video init: Failed to add cdev\n");
        goto fail_cdev;
    }

    // Create the device class
    cl = class_create(THIS_MODULE, "video");
    if (IS_ERR(cl)) {
        printk(KERN_ERR "Video init: Failed to create device class\n");
        ret = PTR_ERR(cl);
        goto fail_class;
    }

    // Create the device file
    if (device_create(cl, NULL, dev_num, NULL, "video") == NULL) {
        printk(KERN_ERR "Video init: Failed to create device file\n");
        ret = -ENOMEM;
        goto fail_device;
    }

    // Map the lightweight bridge
    lw_bridge_base = ioremap(LW_BRIDGE_BASE, LW_BRIDGE_SPAN);
    if (!lw_bridge_base) {
        printk(KERN_ERR "Video init: Failed to map lightweight bridge\n");
        ret = -ENOMEM;
        goto fail_lw_bridge;
    }

    // Map pixel buffer controller
    pixel_ctrl_ptr = lw_bridge_base + (PIXEL_BUF_CTRL_BASE / 4);
    get_screen_specs(pixel_ctrl_ptr);
    printk(KERN_INFO "Video init: Screen specs obtained - %dx%d\n", resolution_x, resolution_y);

    // Map pixel buffer
    pixel_buffer = ioremap(FPGA_ONCHIP_BASE, FPGA_ONCHIP_SPAN);
    if (!pixel_buffer) {
        printk(KERN_ERR "Video init: Failed to map pixel buffer\n");
        ret = -ENOMEM;
        goto fail_pixel_buffer;
    }

    clear_screen();
    printk(KERN_INFO "Video init: Screen cleared\n");

    printk(KERN_INFO "Video init: Device /dev/video created successfully\n");
    return 0;

fail_pixel_buffer:
    iounmap(lw_bridge_base);
fail_lw_bridge:
    device_destroy(cl, dev_num);
fail_device:
    class_destroy(cl);
fail_class:
    cdev_del(&video_cdev);
fail_cdev:
    unregister_chrdev_region(dev_num, 1);
    printk(KERN_ERR "Video init: Initialization failed\n");
    return ret;
}

static void __exit video_exit(void) {
    iounmap(pixel_buffer);
    iounmap(lw_bridge_base);
    device_destroy(cl, dev_num);
    class_destroy(cl);
    cdev_del(&video_cdev);
    unregister_chrdev_region(dev_num, 1);
    printk(KERN_INFO "Video exit: Device /dev/video removed\n");
}

module_init(video_init);
module_exit(video_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Michael Harris");
MODULE_DESCRIPTION("Video Device Driver for VGA Display");