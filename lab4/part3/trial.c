#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#define KEY_DEVICE "/dev/KEY"
#define SW_DEVICE "/dev/SW"
#define STOPWATCH_DEVICE "/dev/stopwatch"

// Function to read from a device file and return its integer value
int read_device(const char *device) {
    int fd = open(device, O_RDONLY);
    if (fd < 0) {
        perror("Failed to open device");
        return -1;
    }

    char value_str[4];  // Adjust size as needed
    if (read(fd, value_str, sizeof(value_str)) < 0) {
        perror("Failed to read device");
        close(fd);
        return -1;
    }

    close(fd);

    // Convert string (representing the switch state) to integer
    int value = atoi(value_str);
    return value;
}

// Function to write a command to the stopwatch device
void write_stopwatch(const char *command) {
    int fd = open(STOPWATCH_DEVICE, O_WRONLY);
    if (fd < 0) {
        perror("Failed to open stopwatch device");
        return;
    }

    if (write(fd, command, strlen(command)) < 0) {
        perror("Failed to write to stopwatch device");
    }

    close(fd);
}

// Function to read the current stopwatch time from the device
void read_stopwatch_time(int *minutes, int *seconds, int *hundredths) {
    int fd = open(STOPWATCH_DEVICE, O_RDONLY);
    if (fd < 0) {
        perror("Failed to open stopwatch device");
        return;
    }

    char time_str[16];
    if (read(fd, time_str, sizeof(time_str)) < 0) {
        perror("Failed to read from stopwatch device");
    } else {
        sscanf(time_str, "%2d:%2d:%2d", minutes, seconds, hundredths);
    }

    close(fd);
}

int main() {
    int previous_key_state = 0;
    int stopwatch_running = 0;  // 0 for paused, 1 for running
    int minutes, seconds, hundredths;

    printf("Starting stopwatch control program...\n");

    while (1) {
        // Read the current state of the KEY and SW devices
        int key_state = read_device(KEY_DEVICE);
        int switch_state = read_device(SW_DEVICE);

        // Check if reading from devices failed
        if (key_state < 0 || switch_state < 0) {
            printf("Failed to read from KEY or SW devices. Retrying...\n");
            usleep(500000);  // Wait for 500ms before retrying
            continue;
        }

        // Print the current state for debugging purposes
        printf("KEY state: %d, SW state: %d\n", key_state, switch_state);

        // Read the current stopwatch time before making any changes
        read_stopwatch_time(&minutes, &seconds, &hundredths);

        // Detect KEY0 press for toggling run/pause
        if ((key_state & 0x1) && !(previous_key_state & 0x1)) {
            if (stopwatch_running) {
                printf("Pausing stopwatch...\n");
                write_stopwatch("stop");
                stopwatch_running = 0;
            } else {
                printf("Starting stopwatch...\n");
                write_stopwatch("run");
                stopwatch_running = 1;
            }
        }

        // Detect KEY1 press to set DD (hundredths of seconds)
        if ((key_state & 0x2) && !(previous_key_state & 0x2)) {
            int dd_value = switch_state % 100;  // Limit to 99 for DD
            char command[16];
            snprintf(command, sizeof(command), "%02d:%02d:%02d", minutes, seconds, dd_value);
            printf("Setting DD to %02d (from switches)\n", dd_value);
            write_stopwatch(command);
        }

        // Detect KEY2 press to set SS (seconds)
        if ((key_state & 0x4) && !(previous_key_state & 0x4)) {
            int ss_value = switch_state % 60;  // Limit to 59 for SS
            char command[16];
            snprintf(command, sizeof(command), "%02d:%02d:%02d", minutes, ss_value, hundredths);
            printf("Setting SS to %02d (from switches)\n", ss_value);
            write_stopwatch(command);
        }

        // Detect KEY3 press to set MM (minutes)
        if ((key_state & 0x8) && !(previous_key_state & 0x8)) {
            int mm_value = switch_state % 60;  // Limit to 59 for MM
            char command[16];
            snprintf(command, sizeof(command), "%02d:%02d:%02d", mm_value, seconds, hundredths);
            printf("Setting MM to %02d (from switches)\n", mm_value);
            write_stopwatch(command);
        }

        // Periodically print the current stopwatch time (every 1 second)
        printf("Stopwatch time: %02d:%02d:%02d\n", minutes, seconds, hundredths);

        // Update the previous key state for edge detection
        previous_key_state = key_state;

        // Sleep for a short period (1 second)
        sleep(1);
    }

    return 0;
}
