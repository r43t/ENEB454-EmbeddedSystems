#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>

#define VGA_DEVICE "/dev/video"
#define BUFFER_SIZE 128
#define WHITE 0xFFFF

// Global variables
volatile sig_atomic_t stop = 0;
int vga_fd;             // address to store device file
int x1, y1, x2, y2;     // Initial coordinates
int x[2] = {0, 319}, y[2] = {0, 0};

// Function prototypes
void cleanup(int signum);
void set_pixel();

// Function to send a pixel command to the VGA device
void set_pixel() {
   char buffer[BUFFER_SIZE];
   static int prev_x[2], prev_y[2];
   int len, i;

   // Clear the previous line
   len = snprintf(buffer, BUFFER_SIZE, "line %d,%d %d,%d %x\n", prev_x[0], prev_y[0], prev_x[1], prev_y[1], 0); // Black Line
   write(vga_fd, buffer, len);

   // Draw new line
   len = snprintf(buffer, BUFFER_SIZE, "line %d,%d %d,%d %x\n", x[0], y[0], x[1], y[1], WHITE);
   write(vga_fd, buffer, len);

   // Update previous line
   for (i = 0; i < 2; i++) {
      prev_x[i] = x[i];
      prev_y[i] = y[i];
   }
}

int main() 
{
   signal(SIGINT, cleanup); // Handle Ctrl+C to stop animation

   int direction = 1; // up = 1; down = -1

   // Open device file for writing commands
   vga_fd = open("/dev/video", O_WRONLY);
   if (vga_fd < 0) {
      perror("Failed to open VGA device");
      return 1;
   }
   
   while (!stop)
   {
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
      write(vga_fd, "clear\n", 6);

      // Draw the line
      set_pixel();
      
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
   write(vga_fd, "clear\n", 6);
   close(vga_fd);
}
