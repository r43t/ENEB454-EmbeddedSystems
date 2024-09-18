#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <errno.h>

#define HEX_BASE 10  // Hex display base

volatile sig_atomic_t stop;
void catchSIGINT(int signum) {
    stop = 1;
}

int main() {
    int sw_fd, key_fd, ledr_fd, hex_fd, chardev_fd;
    unsigned int switch_value, key_value, sum = 0;
    char sw_buffer[4], key_buffer[4], hex_buffer[8];
    
    // Signal handling for clean exit
    signal(SIGINT, catchSIGINT);

    // Open device files
    // Open the character device driver for read/write
    if ((sw_fd = open("/dev/SW", O_RDWR)) == -1) {
		printf("Error opening /dev/SW: %s\n", strerror(errno));
		return -1;
	}
    if ((key_fd = open("/dev/KEY", O_RDWR)) == -1) {
		printf("Error opening /dev/KEY: %s\n", strerror(errno));
		return -1;
	}
    if ((chardev_fd = open("/dev/chardev", O_RDWR)) == -1) {
		printf("Error opening /dev/chardev: %s\n", strerror(errno));
		return -1;
	}
    if ((ledr_fd = open("/dev/LEDR", O_RDWR)) == -1) {
		printf("Error opening /dev/LEDR: %s\n", strerror(errno));
		return -1;
	}
    if ((hex_fd = open("/dev/HEX", O_RDWR)) == -1) {
		printf("Error opening /dev/HEX: %s\n", strerror(errno));
		return -1;
	}
    if (sw_fd < 0 || key_fd < 0 || ledr_fd < 0 || hex_fd < 0) {
        printf("Error opening device files: %s\n", strerror(errno));
        return -1;
    }

    while (!stop) {
        // Read KEY press
        lseek(key_fd, 0, SEEK_SET);
        if (read(key_fd, key_buffer, 4) > 0) {
            key_value = atoi(key_buffer);
            if (key_value == 1) {  // Only proceed on a key press
                // Read switch values
                lseek(sw_fd, 0, SEEK_SET);
                read(sw_fd, sw_buffer, 4);
                switch_value = atoi(sw_buffer);

                // Write to LEDR
                write(ledr_fd, sw_buffer, strlen(sw_buffer));

                // Update sum and display on HEX
                sum += switch_value;
                snprintf(hex_buffer, sizeof(hex_buffer), "%06X", sum);
                write(hex_fd, hex_buffer, strlen(hex_buffer));

                // Delay to avoid bouncing
                usleep(300000);
            }
        }
    }

    // Close device files
    close(sw_fd);
    close(key_fd);
    close(ledr_fd);
    close(hex_fd);

    return 0;
}
