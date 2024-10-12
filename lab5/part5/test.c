#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <time.h>
#include <stdbool.h>
#include <fcntl.h>
#include <sys/ioctl.h>

#define WIDTH 80
#define HEIGHT 24
#define MAX_OBJECTS 20 // Upper limit for the number of objects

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
int num_objects = 7;      // Starting with 7 objects
bool draw_lines = true;   // Whether to draw lines between objects

// Object properties (instead of struct)
int x[MAX_OBJECTS], y[MAX_OBJECTS];
int dx[MAX_OBJECTS], dy[MAX_OBJECTS];
char symbol[MAX_OBJECTS];
char color[MAX_OBJECTS];

void plot_pixel(int x, int y, char color, char c);
void bresenham(int x1, int y1, int x2, int y2);
void cleanup(int signum);
void drawScreen();
void updatePositions();
void initializeObjects();
void check_input();

void cleanup(int signum) {
   stop = 1;
   printf("\e[?25h\e[0m"); // Show cursor and reset color
   printf("\e[2J");        // Clear the screen
   fflush(stdout);
   exit(0); // Exit the program
}

void plot_pixel(int x, int y, char color, char c) {
   printf("\e[%2dm\e[%d;%dH%c", color, y, x, c);
   fflush(stdout);
}

void bresenham(int x1, int y1, int x2, int y2) {
   int err, delta_x, delta_y, step_x, step_y;
   bool is_steep = abs(y2 - y1) > abs(x2 - x1);
   if (is_steep) {
      int temp = x1; x1 = y1; y1 = temp;
      temp = x2; x2 = y2; y2 = temp;
   }
   if (x1 > x2) {
      int temp = x1; x1 = x2; x2 = temp;
      temp = y1; y1 = y2; y2 = temp;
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
   char symbols[MAX_OBJECTS] = {'x', '|', '"', '^', '-', '+', '~'};
   char colors[MAX_OBJECTS] = {RED, GREEN, YELLOW, CYAN, WHITE, BLUE, MAGENTA};
   int i;
   for (i = 0; i < num_objects; i++) {
      x[i] = rand() % WIDTH;
      y[i] = rand() % HEIGHT;
      dx[i] = (rand() % 2) == 0 ? -1 : 1;
      dy[i] = (rand() % 2) == 0 ? -1 : 1;
      symbol[i] = symbols[i % 7];
      color[i] = colors[i % 7];
   }
}

void drawScreen() {
   printf("\e[H\e[J"); // ANSI escape code to clear the screen
   int i;
   for (i = 0; i < num_objects; i++) {
      plot_pixel(x[i], y[i], color[i], symbol[i]);
      if (draw_lines && i < num_objects - 1) {
         bresenham(x[i], y[i], x[i + 1], y[i + 1]);
      }
   }
   // Connect last point back to first to form a closed shape
   if (draw_lines) {
      bresenham(x[num_objects - 1], y[num_objects - 1], x[0], y[0]);
   }
}

void updatePositions() {
   int i;
   for (i = 0; i < num_objects; i++) {
      x[i] += dx[i];
      y[i] += dy[i];
      if (x[i] <= 0 || x[i] >= WIDTH - 1) dx[i] *= -1;
      if (y[i] <= 0 || y[i] >= HEIGHT - 1) dy[i] *= -1;
   }
}

// Function to check input from KEYs and SWs
void check_input() {
    int key_fd, sw_fd;
    unsigned int key_state, sw_state;
   
    // Open and read from KEY and SW device files
    key_fd = open("/dev/KEY", O_RDONLY);
    sw_fd = open("/dev/SW", O_RDONLY);
   
    if (key_fd != -1 && sw_fd != -1) {
        read(key_fd, &key_state, sizeof(key_state));
        read(sw_fd, &sw_state, sizeof(sw_state));

        // Debugging: Print the key and switch state
        printf("Key state: %x\n", key_state);
        printf("Switch state: %x\n", sw_state);

        // Handle KEY presses
        if (key_state & 0x1) { // KEY0 pressed
            if (animation_time.tv_nsec > 20000000L) {
                animation_time.tv_nsec -= 20000000L; // Increase speed
            }
        }
        if (key_state & 0x2) { // KEY1 pressed
            if (animation_time.tv_nsec < 900000000L) {
                animation_time.tv_nsec += 20000000L; // Decrease speed
            }
        }
        if (key_state & 0x4 && num_objects + 1 <= MAX_OBJECTS) { // KEY2 pressed
            num_objects += 1; // Increase objects
        }
        if (key_state & 0x8 && num_objects > 1) { // KEY3 pressed
            num_objects -= 1; // Decrease objects
        }

        // Check SW state to toggle line drawing
        draw_lines = !(sw_state & 0x1);  // Only draw lines if SW0 is off

        close(key_fd);
        close(sw_fd);
    }
}


int main() {
   signal(SIGINT, cleanup); // Handle Ctrl+C to stop animation

   initializeObjects();  // Initialize objects with random positions and directions

   animation_time.tv_sec = 0;
   animation_time.tv_nsec = 500000000L; // 500 ms

   printf("\e[?25l"); // Hide cursor

   while (!stop) {
      check_input();    // Check for key and switch inputs
      drawScreen();     // Draw the objects and lines
      updatePositions();// Update the positions of the objects
      nanosleep(&animation_time, NULL);  // Sleep for specified time
   }

   cleanup(0);  // Cleanup and show cursor
   return 0;
}
