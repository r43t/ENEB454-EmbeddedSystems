#include <stdio.h>
#include <unistd.h> // For usleep function
#include <signal.h> // For signal handling

#define CYAN 36
// Function prototypes
void draw_line(int y);
void cleanup(int signum); // Cleanup function

int main(void) {
   int current_row = 1; // Starting row
   int direction = 1;   // 1 for down, -1 for up
   // cleanup function for SIGINT (Ctrl + C)
   signal(SIGINT, cleanup);

   printf("\e[2J"); // Clear the screen
   printf("\e[?25l"); // Hide the cursor
   while (1) {
      // Clear the screen
      printf("\e[2J");
      // Draw the line at the current position
      draw_line(current_row);
      // Sleep to slow down the animation
      usleep(200000); // 200 milliseconds

      // Update the current_row based on direction
      current_row += direction; // Update position
      // Check if top or bottom row is reached to reverse direction
      if (current_row >= 24) { // 24 is the last row in the terminal
         current_row = 24; // Stay at the 24th (bottom) row 
         direction = -1; // Change direction to up
      } else if (current_row <= 1) {
         current_row = 1; // Stay at the 1st (top) row
         direction = 1; // Change direction to down
      }
   }
   return 0;
}

void draw_line(int y) {
   printf("\e[%d;1H", y); // Move cursor to the specified row
   for (int x = 1; x <= 80; x++) {
      printf("\e[%dm*", CYAN); // Set color to cyan
   }
   printf("\e[0m"); // Reset color after drawing the line
   fflush(stdout);
}

void cleanup(int signum) {
   // Reset terminal settings
   printf("\e[?25h"); // Show the cursor
   printf("\e[0m"); // Reset colors
   fflush(stdout);
   exit(0); // Exit the program
}
