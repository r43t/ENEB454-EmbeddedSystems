#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

#define VGA_DEVICE "/dev/video"
#define WHITE 0xFFFF

// Global variables
volatile sig_atomic_t stop = 0;
FILE *vga_file = NULL; // Global file pointer for VGA device

// Function prototypes
void cleanup(int signum);
void set_pixel(FILE *vga_file, int x1, int y1, int x2, int y2, unsigned int color);

// Function to send a pixel command to the VGA device
void set_pixel(FILE *vga_file, int x1, int y1, int x2, int y2, unsigned int color) {
    if (vga_file == NULL) {
        perror("VGA device file is not open");
        exit(EXIT_FAILURE);
    }
    // Create command string
    fprintf(vga_file, "pixel %d,%d %d,%d 0x%06X\n", x1, y1, x2, y2, color);
    fflush(vga_file); // Ensure command is written immediately
}

int main() {
    signal(SIGINT, cleanup); // Handle Ctrl+C to stop animation

    int direction = 1; // up = 1; down = -1
    int x1 = 0, y1 = 0, x2 = 319, y2 = 0; // Initial line at top row
    unsigned int color = WHITE; // White color

    // Open device file for writing commands
    vga_file = fopen(VGA_DEVICE, "w");
    if (vga_file == NULL) {
        perror("Failed to open VGA device");
        return EXIT_FAILURE;
    }

    while (!stop) {
        // First, check boundary conditions before drawing
        if (y1 >= 239) {
            direction = -1; // Reverse direction to go up
            y1 = 239; // Set to bottom boundary
            y2 = 239; // Ensure line matches y2
        } else if (y1 <= 0) {
            direction = 1; // Reverse direction to go down
            y1 = 0; // Set to upper boundary
            y2 = 0; // Ensure line matches y2
        }

        // Clear the screen
        fprintf(vga_file, "clear\n");
        fflush(vga_file);  // Ensure command is sent

        // Draw the line
        set_pixel(vga_file, x1, y1, x2, y2, WHITE); // White Line
        
        // Update position
        y1 += direction; // Move the line up or down
        y2 += direction;

        // Sync with VGA controller
        fprintf(vga_file, "sync\n");    
        fflush(vga_file);  // Ensure sync command is sent
    }
    
    cleanup(0); // Cleanup resources
    return 0;
}

void cleanup(int signum) {
    stop = 1;

    if (vga_file != NULL) { // Check if vga_file is still open
        fprintf(vga_file, "clear\n");
        fflush(vga_file);  // Ensure command is sent
        fclose(vga_file);  // Close the file to release resources
        vga_file = NULL;   // Prevent double fclose or reuse
    }

    exit(0); // Exit the program
}
