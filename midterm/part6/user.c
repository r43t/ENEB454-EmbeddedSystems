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
#define MAX_OBJECTS 20 // Upper limit for the number of objects
// Colors
#define RED 0xF800
#define GREEN 0x003F
#define YELLOW 0xFFFF
#define CYAN 0x3FFF
#define WHITE 0xFFFF
#define BLUE 0x001F
#define MAGENTA 0x1F1F

// Global variables
volatile sig_atomic_t stop = 0;
int vga_fd;       // pointer for vga device file
struct timespec animation_time;
volatile int frame_count = 0;

// Arrays to represent object properties
int x[MAX_OBJECTS], y[MAX_OBJECTS]; // Position arrays
int dx[MAX_OBJECTS], dy[MAX_OBJECTS]; // Direction arrays
int colors[MAX_OBJECTS] = {RED, GREEN, YELLOW, CYAN, WHITE, BLUE, MAGENTA}; // Color codes
bool draw_lines = true;   // Whether to draw lines between objects
volatile int num_objects = 7;    // initial number of objects in the chain
int prev_x[MAX_OBJECTS] = {0}, prev_y[MAX_OBJECTS] = {0};

// Function prototypes
void cleanup(int signum);
void updatePositions();
void initializeObjects();
void drawScreen();
void check_input();

int main() {
   signal(SIGINT, cleanup); // Handle Ctrl+C to stop animation

   // Open device file for writing commands
   vga_fd = open("/dev/video", O_WRONLY);
   if (vga_fd == -1) {
      perror("Failed to open VGA device");
      return 1;
   }

   initializeObjects();  // Initialize objects positions and directions

   animation_time.tv_sec = 0;
   animation_time.tv_nsec = 30000000L; // 30 ms
   // Initial screen setup
   drawScreen();

   while (!stop) {
      check_input();    // Check for key and switch inputs
      updatePositions();  // Update the positions of the objects
      drawScreen();       // Draw the objects and lines
      frame_count++;
      nanosleep(&animation_time, NULL);  // Sleep for specified time
   }

   cleanup(0);  // Cleanup and show cursor
   return 0;
}

// Function to check input from KEYs and SWs
void check_input() {
   int key_fd, sw_fd;
   char key_state[4];
   int sw_state;
   // Open and read from KEY and SW device files
   key_fd = open("/dev/KEY", O_RDONLY);
   sw_fd = open("/dev/SW", O_RDONLY);
   if (key_fd != -1 && sw_fd != -1) {
      read(key_fd, key_state, sizeof(key_state));
      read(sw_fd, &sw_state, sizeof(sw_state));
      // Handle KEY presses
      if (key_state[0] & 0x1) {     // KEY0
         animation_time.tv_nsec -= 20000000L; // Increase speed
         if (animation_time.tv_nsec < 10000000L) { 
            animation_time.tv_nsec = 10000000L; // Set a minimum sleep time (fastest speed)
         }
      }
      if (key_state[0] & 0x2) {     // KEY1
         animation_time.tv_nsec += 20000000L; // Decrease speed
         if (animation_time.tv_nsec > 999999999L) { 
            animation_time.tv_nsec = 999999999L; // Set a maximum sleep time (slowest speed)
         }
      }
      if (key_state[0] & 0x4 && num_objects + 1 <= MAX_OBJECTS) { // KEY2
         num_objects += 1; // Increase objects
         write(vga_fd, "clear\n", 6);  
         initializeObjects();       // Reinitialize boxes after clearing screen 
      }
      if (key_state[0] & 0x8 && num_objects > 1) {    // KEY3
         num_objects -= 1; // Decrease objects
         write(vga_fd, "clear\n", 6);
         initializeObjects();
      }
      // Check SW state to toggle line drawing
      draw_lines = (sw_state > 0) ? false : true; // Turn off line if any switch is on
      close(key_fd);
      close(sw_fd);
   }
}

void initializeObjects() {
   srand(time(NULL));  // Seed the random number generator
   int i;
   for (i = 0; i < num_objects; i++) {
      x[i] = rand() % (WIDTH - 2) + 1; // Ensure x is within bounds
      y[i] = rand() % (HEIGHT - 2) + 1; // Ensure y is within bounds
      dx[i] = (rand() % 2) == 0 ? -1 : 1; // Random direction
      dy[i] = (rand() % 2) == 0 ? -1 : 1; // Random direction
   }
}

// Draw new screen layout
void drawScreen() {
   char buffer[64];  // Buffer for commands to send to the VGA device
   int i, char_x = 0, char_y = 0;
   
   // Clear previous boxes
   for (i = 0; i < num_objects; i++) {
      // Clear the previous box only if the position has changed
      if (x[i] != prev_x[i] || y[i] != prev_y[i]) {
         // Clear previous box
         snprintf(buffer, sizeof(buffer), "box %d,%d %d,%d %x\n", prev_x[i] - 1, prev_y[i] - 1, prev_x[i] + 1, prev_y[i] + 1, 0); // Color 0 for clearing
         write(vga_fd, buffer, sizeof(buffer));
      }

      // Draw the new box
      snprintf(buffer, sizeof(buffer), "box %d,%d %d,%d %x\n", x[i] - 1, y[i] - 1, x[i] + 1, y[i] + 1, colors[i]); // Draw with the assigned color
      write(vga_fd, buffer, sizeof(buffer));
   }

   // Clear previous lines connecting the boxes
   for (i = 0; i < num_objects - 1; i++) {
      snprintf(buffer, sizeof(buffer), "line %d,%d %d,%d %x\n", prev_x[i], prev_y[i], prev_x[i + 1], prev_y[i + 1], 0); // Clear previous line
      write(vga_fd, buffer, sizeof(buffer));
   }

   // Clear the line connecting the last box to the first box
   snprintf(buffer, sizeof(buffer), "line %d,%d %d,%d %x\n", prev_x[num_objects - 1], prev_y[num_objects - 1], prev_x[0], prev_y[0], 0); // Clear previous line from last to first box
   write(vga_fd, buffer, sizeof(buffer));

   // Draw new lines connecting the current boxes
   for (i = 0; i < num_objects - 1; i++) {
      if (draw_lines) {
         snprintf(buffer, sizeof(buffer), "line %d,%d %d,%d %x\n", x[i], y[i], x[i + 1], y[i + 1], WHITE); // Draw new line in WHITE
         write(vga_fd, buffer, sizeof(buffer));
      }
   }

   // Connect the last box to the first box
   if (draw_lines) {
      snprintf(buffer, sizeof(buffer), "line %d,%d %d,%d %x\n", x[num_objects - 1], y[num_objects - 1], x[0], y[0], WHITE); // Draw line from last box to first box
      write(vga_fd, buffer, sizeof(buffer));
   }

   // Update previous positions
   for (i = 0; i < num_objects; i++) {
      prev_x[i] = x[i];
      prev_y[i] = y[i];
   }

   // Clear previous frame counter text in the upper-left corner
   // snprintf(buffer, sizeof(buffer), "text %d,%d              \n", char_x, char_y, clear_msg);
   write(vga_fd, "erase\n", 6);

   // Draw frame counter in the upper-left corner
   snprintf(buffer, sizeof(buffer), "text %d,%d Frame: %d\n", char_x, char_y, frame_count);
   write(vga_fd, buffer, sizeof(buffer));
}

void updatePositions() {
   int i;
   for (i = 0; i < num_objects; i++) {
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

void cleanup(int signum) {
   stop = 1;
   if (vga_fd >= 0) {  // Close using vga_fd, not vga_file
      write(vga_fd, "clear\n", 6);
      write(vga_fd, "erase\n", 6);
      close(vga_fd);
   }
}
