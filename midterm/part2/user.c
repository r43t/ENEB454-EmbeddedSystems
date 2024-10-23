#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define VGA_DEVICE "/dev/video"
#define video_BYTES 8
#define RED 0xF800
#define BLUE 0x001F
#define YELLOW 0xFFE0
#define GREEN 0x07E0
#define WHITE 0xFFFF

// Function to send a pixel command to the VGA device
void set_pixel(int x1, int y1, int x2, int y2, unsigned int color) {
   FILE *vga_file = fopen(VGA_DEVICE, "w");
   if (vga_file == NULL) {
      perror("Failed to open VGA device");
      exit(EXIT_FAILURE);
   }

   // Create command string
   fprintf(vga_file, "pixel %d,%d %d,%d 0x%06X\n", x1, y1, x2, y2, color);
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
   set_pixel(0,0,100,100, BLUE); // Blue Line
   set_pixel(17,178,300,19, RED); // Red Line
   set_pixel(15,100,219,33, YELLOW); // Yellow line
   set_pixel(30,90,111,200, GREEN); // Green Line
   set_pixel(4,10,4,200, WHITE); // White Line

   printf("Filled the screen with 5 lines\n");
   return 0;
}
