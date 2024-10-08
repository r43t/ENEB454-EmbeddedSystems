#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#define CYAN 36
#define WHITE 37

// Function prototypes
void plot_pixel(int, int, char, char);
void bresenham(int x1, int y1, int x2, int y2);

int main(void) {
   char c;

	printf ("\e[2J"); 					// clear the screen
  	printf ("\e[?25l");					// hide the cursor

   bresenham(1,1, 12,5);            // Line 1
   bresenham(1,1, 3,24);            // Line 2
   bresenham(1,1, 18,24);           // Line 3
   bresenham(1,1, 80,24);           // Line 4
   bresenham(1,1, 80, 10);          // Line 5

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
   err = -(delta_x / 2);   // error variable 

   for (x1 = 1,y1 = 1;x1 < x2;++x1) {
      plot_pixel(is_steep ? y1 : x1, is_steep ? x1 : y1, CYAN, '*');
      err = err + delta_y;
      if (err >= 0) {
         y1 = y1 + 1;
         err = err - delta_x;
      }
   }
}