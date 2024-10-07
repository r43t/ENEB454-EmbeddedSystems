#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <unistd.h> // For usleep function
#include <signal.h> // For signal handling

#define BLACK 30
#define RED 31
#define GREEN 32
#define YELLOW 33
#define BLUE 34
#define MAGENTA 35
#define CYAN 36
#define WHITE 37

// Global Variables
volatile sig_atomic_t stop;
struct timespec animation_time;
int count = 5;

// Function prototypes
void cleanup(int);
void plot_pixel(int x, int y, char color, char c);
void bresenham(int x1, int y1, int x2, int y2);


int main(void) {
   srand(time(NULL));      // Start random generator with current time
   char c;
   int min_x = 0, max_x = 80, min_y = 0, max_y = 24;  // x and y bounds
   int i, n, x, y;


   for (i = 0;i < count;i++) {
      x = rand() % (max_x - min_x + 1) + min_x;
      y = rand() % (max_y - min_y + 1) + min_y;
      plot_pixel(x, y, RED, "x");
   }

   signal(SIGINT, cleanup);     // Catch SIGINT from ^C instead of abruptly closing this program
   // set random initial position, "delta", and color for all Xs

	
   printf ("\e[2J"); 					// clear the screen
  	printf ("\e[?25l");					// hide the cursor

   fflush(stdout);
   
   animation_time.tv_sec = 0;
   // Initialize the points on the screen


	c = getchar ();						// wait for user to press return
	printf ("\e[2J"); 					// clear the screen
	printf ("\e[%2dm", WHITE);			// reset foreground color
	printf ("\e[%d;%dH", 1, 1);		// move cursor to upper left
	printf ("\e[?25h");					// show the cursor
	fflush (stdout);
}

void plot_pixel(int x, int y, char color, char c)
{
  	printf ("\e[%2dm\e[%d;%dH%c", color, y, x, c);
  	fflush (stdout);
}

void bresenham(int x1, int y1, int x2, int y2) {
   int err, delta_x, delta_y;
   int temp1, temp2;
   bool is_steep;
   is_steep = (abs(y2 - y1) > abs(x2 - x1));
   
   if (is_steep) {
      // Swap x1 and y1
      temp1 = x1;
      x1 = y1;
      y1 = temp1;
      // Swap x2 and y2
      temp2 = x2;
      x2 = y2;
      y2 = temp2;
   }
   if (x1 > x2) {
      // Swap x1 and x2
      temp1 = x1;
      x1 = x2;
      x2 = temp1;
      // Swap y1 and y2
      temp2 = y1;
      y1 = y2;
      y2 = temp2;
   }

   // calculate the slope variables
   delta_x = x2 - x1;
   delta_y = y2 - y1;
   err = -(delta_x / 2);   // error valuable 

   for (x1 = 1,y1 = 1;x1 < x2;++x1) {
      plot_pixel(is_steep ? y1 : x1, is_steep ? x1 : y1, CYAN, '*');
      err = err + delta_y;
      if (err >= 0) {
         y1 = y1 + 1;
         err = err - delta_x;
      }
   }
}

void cleanup(int signum) {
   // Reset terminal settings
   printf("\e[?25h"); // Show the cursor
   printf("\e[0m"); // Reset colors
   fflush(stdout);
   exit(0); // Exit the program
}
