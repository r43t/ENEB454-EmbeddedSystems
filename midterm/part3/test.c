#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>

#define WHITE 0xFFFF

// Global variables
volatile sig_atomic_t stop = 0;
int vga_fd;

// Function prototypes
void cleanup(int signum);
void set_pixel(int x1, int y1, int x2, int y2, unsigned int color);

// Function to send a pixel command to the VGA device
void set_pixel(int x1, int y1, int x2, int y2, unsigned int color) {
    char buffer[64];  // Buffer for commands to send to the VGA device
    
    // Create and send command string to file
    snprintf(buffer, sizeof(buffer), "pixel %d,%d %d,%d %x\n", x1, y1, x2, y2, color); // Draw new line in WHITE
    write(vga_fd, buffer, sizeof(buffer));

}

int main() {
    signal(SIGINT, cleanup); // Handle Ctrl+C to stop animation

    int direction = 1; // up = 1; down = -1
    int x1 = 0, y1 = 0, x2 = 319, y2 = 0; // Initial line at top row
    unsigned int color = WHITE; // White color

    // Open device file for writing commands
    vga_fd = open("/dev/video", O_WRONLY);
    if (vga_fd == -1) {
        perror("Failed to open VGA device");
        return 1;
    }
    // Infinite loop
    while (!stop) {
        // First, check boundary conditions before drawing
        if (y1 >= 239) {
            direction = -1; // Reverse direction to go up
        }
        if (y2 <= 0) {
            direction = 1; // Reverse direction to go down
        }

        // Clear the screen
        write(vga_fd, "clear\n", 6);
        // Draw the line
        set_pixel(x1, y1, x2, y2, WHITE);
        // Update position
        y1 += direction; // Move the line up or down
        y2 += direction;
        // Sync with VGA controller
        write(vga_fd, "sync\n", 5);   
    }
    
    cleanup(0); // Cleanup resources
    return 0;
}

void cleanup(int signum) {
    stop = 1;       
    // Clear screen and close file
    if (vga_fd >= 0) {
        write(vga_fd, "clear\n", 6); 
        close(vga_fd);
    }
}
