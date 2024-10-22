#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define VGA_DEVICE "/dev/video"

// Function to send a pixel command to the VGA device
void set_pixel(int x, int y, unsigned int color) {
    FILE *vga_file = fopen(VGA_DEVICE, "w");
    if (vga_file == NULL) {
        perror("Failed to open VGA device");
        exit(EXIT_FAILURE);
    }

    // Create command string
    fprintf(vga_file, "pixel %d,%d 0x%06X\n", x, y, color);
    fclose(vga_file);
}

int main() {
    int width = 320;  // Screen width
    int height = 240; // Screen height
    int x, y;
    unsigned int color = 0xFFFF; // White color

    // Clear the screen first
    FILE *vga_file = fopen(VGA_DEVICE, "w");
    if (vga_file == NULL) {
        perror("Failed to open VGA device");
        return EXIT_FAILURE;
    }
    fprintf(vga_file, "clear\n");
    fclose(vga_file);

    // Fill the VGA screen with the specified color
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            set_pixel(x, y, color);
        }
    }

    printf("Filled the screen with color 0x%06X\n", color);
    return EXIT_SUCCESS;
}
