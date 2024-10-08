#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <time.h>
#include <stdbool.h>

#define WIDTH 80   // Screen width
#define HEIGHT 24  // Screen height
#define OBJECTS 7  // Number of objects in the chain

#define RED 31
#define GREEN 32
#define YELLOW 33
#define CYAN 36
#define WHITE 37
#define BLUE 34
#define MAGENTA 35

// Global variables
volatile sig_atomic_t stop = 0;
struct timespec animation_time;

// Arrays to represent object properties
int x[OBJECTS], y[OBJECTS];       // Position arrays
int dx[OBJECTS], dy[OBJECTS];     // Direction arrays
char symbols[OBJECTS] = {'x', '|', '"', '^', '-', '+', '~'}; // Symbols for objects
char colors[OBJECTS] = {RED, GREEN, YELLOW, CYAN, WHITE, BLUE, MAGENTA}; // Color codes

// Function prototypes
void plot_pixel(int x, int y, char color, char c);
void bresenham(int x1, int y1, int x2, int y2);
void cleanup(int signum);
void drawScreen();
void updatePositions();
void clearScreen();
void initializeObjects();

int main() {
   signal(SIGINT, cleanup); // Handle Ctrl+C to stop animation

   initializeObjects();  // Initialize objects with random positions and directions

   animation_time.tv_sec = 0;
   animation_time.tv_nsec = 500000000L; // 100 ms

   printf("\e[?25l"); // Hide cursor

   while (!stop) {
      drawScreen();       // Draw the objects and lines
      updatePositions();  // Update the positions of the objects
      nanosleep(&animation_time, NULL);  // Sleep for 100 milliseconds
   }

   cleanup(0);  // Cleanup and show cursor
   return 0;
}

void plot_pixel(int x, int y, char color, char c) {
   printf("\e[%2dm\e[%d;%dH%c", color, y, x, c);
   fflush(stdout);
}

void bresenham(int x1, int y1, int x2, int y2) {
   int err, delta_x, delta_y, step_y;
   bool is_steep = abs(y2 - y1) > abs(x2 - x1);
   if (is_steep) { // Swap x and y if slope is steep
      int temp_x = x1; x1 = y1; y1 = temp_x;
      int temp_y = x2; x2 = y2; y2 = temp_y;
   }
   if (x1 > x2) { // Swap points if necessary
      int temp_x = x1; x1 = x2; x2 = temp_x;
      int temp_y = y1; y1 = y2; y2 = temp_y;
   }
   delta_x = x2 - x1;
   delta_y = abs(y2 - y1);
   err = delta_x / 2;
   step_y = (y1 < y2) ? 1 : -1;

   for (; x1 <= x2; x1++) {
      if (is_steep) {
         plot_pixel(y1, x1, CYAN, '*');
      } else {
         plot_pixel(x1, y1, CYAN, '*');
      }
      err -= delta_y;
      if (err < 0) {
         y1 += step_y;
         err += delta_x;
      }
   }
}

void initializeObjects() {
   srand(time(NULL));  // Seed the random number generator
   int i;
   for (i = 0; i < OBJECTS; i++) {
      x[i] = rand() % WIDTH;
      y[i] = rand() % HEIGHT;
      dx[i] = (rand() % 2) == 0 ? -1 : 1;
      dy[i] = (rand() % 2) == 0 ? -1 : 1;
   }
}

void clearScreen() {
   printf("\e[H\e[J"); // ANSI escape code to clear the screen
}

void drawScreen() {
   clearScreen();
   int i;
   // Draw the objects and connect them with lines
   for (i = 0; i < OBJECTS - 1; i++) {
      plot_pixel(x[i], y[i], colors[i], symbols[i]);
      bresenham(x[i], y[i], x[i + 1], y[i + 1]);
   }
   // Connect the last point back to the first point to close the shape
   plot_pixel(x[OBJECTS - 1], y[OBJECTS - 1], colors[OBJECTS - 1], symbols[OBJECTS - 1]);
   bresenham(x[OBJECTS - 1], y[OBJECTS - 1], x[0], y[0]); // Connect back to the first point
}

void updatePositions() {
   int i;
   for (i = 0; i < OBJECTS; i++) {
      // Move the object
      x[i] += dx[i];
      y[i] += dy[i];

      // Check for collision with screen borders and reverse direction if needed
      if (x[i] <= 0 || x[i] >= WIDTH - 1)
         dx[i] *= -1;
      if (y[i] <= 0 || y[i] >= HEIGHT - 1)
         dy[i] *= -1;
   }
}

void cleanup(int signum) {
   stop = 1;
   printf("\e[?25h\e[0m"); // Show cursor and reset color
   printf("\e[2J");        // Clear the screen
   fflush(stdout);
   exit(0); // Exit the program
}