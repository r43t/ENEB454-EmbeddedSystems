#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#define BUFFER_LEN 16
#define DECIMAL_LEN 6

int main() {
    int sw_fd, key_fd, ledr_fd, hex_fd;
    char buffer[BUFFER_LEN];
    unsigned int sw_val = 0, total_sum = 0;
    ssize_t bytes_read;
    unsigned int key_val = 0, last_key_val = 0;
    char sum_string[DECIMAL_LEN + 1];

    // Open the necessary device files
    if ((sw_fd = open("/dev/SW", O_RDONLY)) == -1) {
        perror("Failed to open /dev/SW");
        return -1;
    }
    if ((key_fd = open("/dev/KEY", O_RDONLY)) == -1) {
        perror("Failed to open /dev/KEY");
        close(sw_fd);
        return -1;
    }
    if ((ledr_fd = open("/dev/LEDR", O_WRONLY)) == -1) {
        perror("Failed to open /dev/LEDR");
        close(sw_fd);
        close(key_fd);
        return -1;
    }
    if ((hex_fd = open("/dev/HEX", O_WRONLY)) == -1) {
        perror("Failed to open /dev/HEX");
        close(sw_fd);
        close(key_fd);
        close(ledr_fd);
        return -1;
    }
    printf("Waiting for KEY press...\n");
    while (1) {
        // Reset the file pointer for the key device
        lseek(key_fd, 0, SEEK_SET);
        bytes_read = read(key_fd, buffer, sizeof(buffer));
        
        if (bytes_read > 0) {
            key_val = strtol(buffer, NULL, 16);

            // Check if a new key press has occurred
            if (key_val != 0 && key_val != last_key_val) {
                last_key_val = key_val;

                // Capture the switch value
                lseek(sw_fd, 0, SEEK_SET);
                bytes_read = read(sw_fd, buffer, sizeof(buffer));
                if (bytes_read > 0) {
                    sw_val = strtol(buffer, NULL, 16);

                    // Update the total sum
                    total_sum += sw_val;

                    // Write the switch value to LEDR
                    snprintf(buffer, BUFFER_LEN, "%x\n", sw_val);
                    write(ledr_fd, buffer, strlen(buffer));

                    // Format the total sum as a zero-padded decimal string
                    snprintf(sum_string, sizeof(sum_string), "%0*u", DECIMAL_LEN, total_sum);
                    sum_string[DECIMAL_LEN] = '\0';

                    // Write the formatted sum to HEX display
                    if (write(hex_fd, sum_string, strlen(sum_string)) != strlen(sum_string)) {
                        perror("Error writing to /dev/HEX");
                    }

                    // Output the current switch value and sum
                    printf("Switch value: %x, Total sum: %u\n", sw_val, total_sum);
                }
            } else if (key_val == 0) {
                last_key_val = 0; // Reset for next key press
            }
        }

        // Pause to reduce CPU load
        usleep(100000);
    }
    
    close(sw_fd);
    close(key_fd);
    close(ledr_fd);
    close(hex_fd);

    return 0;
}
