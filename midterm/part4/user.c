#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <time.h>
#include <stdbool.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include "address_map_arm.h"

#define WIDTH 320   // Screen width
#define HEIGHT 240  // Screen height
#define OBJECTS 7   // Number of objects in the chain
#define RED 0xF800
#define GREEN 0x003F
#define YELLOW 0xFFFF
#define CYAN 0x3FFF
#define WHITE 0xFFFF
#define BLUE 0x001F
#define MAGENTA 0x1F1F
#define VGA_DEVICE "/dev/video"

// Global variables
volatile sig_atomic_t stop = 0;
FILE *vga_file = NULL; // Global file pointer for VGA device

// Arrays to represent object properties
int x[OBJECTS], y[OBJECTS]; // Position arrays
int dx[OBJECTS], dy[OBJECTS]; // Direction arrays
int colors[OBJECTS] = {RED, GREEN, YELLOW, CYAN, WHITE, BLUE, MAGENTA}; // Color codes

// Function prototypes
void cleanup(int signum);
void updatePositions();
void initializeObjects();
void drawScreen();

int main() {
   signal(SIGINT, cleanup); // Handle Ctrl+C to stop animation

   // Open device file for writing commands
   vga_file = fopen(VGA_DEVICE, "w");
   if (vga_file == NULL) {
      perror("Failed to open VGA device");
      return EXIT_FAILURE;
   }

   initializeObjects();  // Initialize objects positions and directions

   while (!stop) {
      fprintf(vga_file, "clear\n");
      drawScreen();       // Draw the objects and lines
      updatePositions();  // Update the positions of the objects
   }

   cleanup(0);  // Cleanup and show cursor
   return 0;
}

void initializeObjects() {
   srand(time(NULL));  // Seed the random number generator
   int i;
   for (i = 0; i < OBJECTS; i++) {
      x[i] = rand() % (WIDTH - 2) + 1; // Ensure x is within bounds
      y[i] = rand() % (HEIGHT - 2) + 1; // Ensure y is within bounds
      dx[i] = (rand() % 2) == 0 ? -1 : 1; // Random direction
      dy[i] = (rand() % 2) == 0 ? -1 : 1; // Random direction
   }
}

void drawScreen() {
   fprintf(vga_file, "clear\n");    // Clear screen
   fflush(vga_file);
   int i;
   // Draw the objects as boxes and connect them with lines
   for (i = 0; i < OBJECTS - 1; i++) {
      fprintf(vga_file, "box %d,%d %d,%d %x\n", x[i] - 1, y[i] - 1, x[i] + 1, y[i] + 1, colors[i]); // Draw box
      fflush(vga_file);
      fprintf(vga_file, "pixel %d,%d %d,%d %x\n", x[i], y[i], x[i + 1], y[i + 1], colors[i]);    // Connect adjacent pixel
      fflush(vga_file);
   }
   // Connect the last point back to the first point to close the shape
   fprintf(vga_file, "box %d,%d %d,%d %x\n", x[OBJECTS - 1] - 1, y[OBJECTS - 1] - 1, x[OBJECTS - 1] + 1, y[OBJECTS - 1] + 1, colors[OBJECTS - 1]);    // Plot last box
   fflush(vga_file);
   fprintf(vga_file, "pixel %d,%d %d,%d %x\n", x[OBJECTS - 1], y[OBJECTS - 1], x[0], y[0], colors[OBJECTS - 1]);
   fflush(vga_file);  // Flush all commands at once
}

// Update the position of box
void updatePositions() 
{
   int i;
   for (i = 0; i < OBJECTS; i++) {
      // Move the object
      x[i] += dx[i];
      y[i] += dy[i];

      // Check for collision with screen borders and reverse direction if needed
      if (x[i] <= 1 || x[i] >= WIDTH - 2)
         dx[i] *= -1;
      if (y[i] <= 1 || y[i] >= HEIGHT - 2)
         dy[i] *= -1;
   }
}

void cleanup(int signum) {
   stop = 1;
   fprintf(vga_file, "clear\n");
   fflush(vga_file);  // Ensure command is sent

   if (vga_file != NULL) {
      fclose(vga_file); // Close the file properly
      vga_file = NULL;  // Prevent reuse after closing
   }
}
