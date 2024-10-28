#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <time.h>
#include <stdbool.h>
#include <fcntl.h>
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

#define BUFFER_SIZE 64

// Global variables
volatile sig_atomic_t stop = 0;
int vga_fd;                      // pointer to device file
int rise = 1, run = 1;                   // speed of travel across screen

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
   vga_fd = open("/dev/video", O_WRONLY);
   if (vga_fd < 0) {
      perror("Failed to open VGA device");
      return 1;
   }
   // Initialize objects positions and directions
   initializeObjects();
   drawScreen();     // draw boxes and lines

   while (!stop) {
      updatePositions();  // Update the positions of the objects
      drawScreen();       // Draw the objects and lines
      usleep(50000);      // Sleep to control animation speed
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
      dx[i] = (rand() % 2) == 0 ? -run : run; // Random direction
      dy[i] = (rand() % 2) == 0 ? -rise : rise; // Random direction
   }
}

void updatePositions() {
   int i;
   for (i = 0; i < OBJECTS; i++) {
      // Move the object
      x[i] += dx[i];
      y[i] += dy[i];

      // Check for collision with screen borders and reverse direction if needed
      if (x[i] <= 1 || x[i] >= WIDTH - 2) {
         dx[i] *= -1;
      }
      if (y[i] <= 1 || y[i] >= HEIGHT - 2) {
         dy[i] *= -1;
      }
   }
}

void drawScreen() {
   // Static arrays to hold the previous positions of boxes
   static int prev_x[OBJECTS], prev_y[OBJECTS];
   int i;
   char buffer[BUFFER_SIZE];
   int len;

   // Clear previous boxes
   for (i = 0; i < OBJECTS; i++) {
      // Clear the previous box only if the position has changed
      if (x[i] != prev_x[i] || y[i] != prev_y[i]) {
         // Clear the previous box
         len = snprintf(buffer, BUFFER_SIZE, "box %d,%d %d,%d %x\n", prev_x[i] - 1, prev_y[i] - 1, prev_x[i] + 1, prev_y[i] + 1, 0);
         write(vga_fd, buffer, len);
      }

      // Draw the new box
      len = snprintf(buffer, BUFFER_SIZE, "box %d,%d %d,%d %x\n", x[i] - 1, y[i] - 1, x[i] + 1, y[i] + 1, colors[i]);
      write(vga_fd, buffer, len);
   }

   // Clear previous lines connecting the boxes
   for (i = 0; i < OBJECTS - 1; i++) {
      len = snprintf(buffer, BUFFER_SIZE, "line %d,%d %d,%d %x\n", prev_x[i], prev_y[i], prev_x[i + 1], prev_y[i + 1], 0);
      write(vga_fd, buffer, len);
   }

   // Clear the line connecting the last box to the first box
   len = snprintf(buffer, BUFFER_SIZE, "line %d,%d %d,%d %x\n", prev_x[OBJECTS - 1], prev_y[OBJECTS - 1], prev_x[0], prev_y[0], 0);
   write(vga_fd, buffer, len);

   // Draw new lines connecting the current boxes
   for (i = 0; i < OBJECTS - 1; i++) {
      len = snprintf(buffer, BUFFER_SIZE, "line %d,%d %d,%d %x\n", x[i], y[i], x[i + 1], y[i + 1], WHITE);
      write(vga_fd, buffer, len);
   }

   // Connect the last box to the first box
   len = snprintf(buffer, BUFFER_SIZE, "line %d,%d %d,%d %x\n", x[OBJECTS - 1], y[OBJECTS - 1], x[0], y[0], WHITE);
   write(vga_fd, buffer, len);

   // Update previous positions
   for (i = 0; i < OBJECTS; i++) {
      prev_x[i] = x[i];
      prev_y[i] = y[i];
   }
}

void cleanup(int signum) {
   stop = 1;
   if (vga_fd >= 0) {
      write(vga_fd, "clear\n", 6);
      close(vga_fd); // Close the file properly
   }
}
