#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>

// Header files
#include "game.h"
#include "draw.h"
#include "address_map_arm.h"
#include "interrupt_ID.h"
// Macros
#define VGA_DEVICE "/dev/video"
#define BUFFER_SIZE 64
#define WALL_HEIGHT 239
// Function Prototypes
void cleanup(int signum);
// Global Variables
int vga_fd;       						// pointer for vga device file
// int power, angle;
// int count;

// Main Function
int main (void) 
{
   int i;
	signal(SIGINT, cleanup); // Handle Ctrl+C to stop animation
	
	// Open device file for writing commands
   vga_fd = open("/dev/video", O_WRONLY);
   if (vga_fd == -1) {
      perror("Failed to open VGA device");
      return 1;
   }
	write(vga_fd, "clear", 5);
	write(vga_fd, "erase", 5);

	intro();						// Welcome Screen
	drawScreen();				// Initial Screen
	check_input();
	draw_cannon(user_angle);
	parabola(power, angle);
	
	// while(!stop) {
	// 	check_input();
	// 	draw_cannon(user_angle);
	// 	count = calc_parabola(power, angle);
	// 	// while (!flag) {
	// 	// 	fly_ball();
	// 	// }
	// 	flag = 0;
	// 	// check_result();
	// 	points++;
	// }
	// cleanup(0);

	return 0;
}

void check_result(int x, int y) {
	int i;

	// Loop through all the bricks to check for a hit
	for (i = 0; i < brick_count; i++) {
		// Tolerance check for the brick's bounds (centered at bricks[i].x, bricks[i].y)
		if (x >= bricks[i].x - 15 && x < bricks[i].x + 15 &&  // Check if within brick's x bounds
			y >= bricks[i].y - 10 && y < bricks[i].y + 10) {  // Check if within brick's y bounds

			// If the coordinates match, increment the score by the brick's value
			current_score += bricks[i].value;
			printf("Hit Brick at (%d, %d) with value %d. New Score: %d\n", bricks[i].x, bricks[i].y, bricks[i].value, current_score);
			
			// Optionally, you can mark the brick as "hit" or remove it, or update it here
			// For example, you can set bricks[i].value to 0 to "destroy" the brick
			bricks[i].value = 0;  // This will remove the brick after being hit
			
			break;  // Exit the loop after the first match, assuming only one brick can be hit at a time
		}
	}
}
