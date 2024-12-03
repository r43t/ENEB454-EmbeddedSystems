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
int current_score;
int num_attempts = 5;

// Main Function
int main (void) 
{
   int i, coord2;
	char current[4];
	signal(SIGINT, cleanup); // Handle Ctrl+C to stop animation
	current_score = 0;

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

	write_text(0, 5, "current: ");

	while (!stop) {
		check_input();
		erase_cannon();
		draw_cannon(user_angle);
		parabola(power, angle);
		num_attempts--;
		flag = 1;
		while(flag != 0) {
			fly_ball();
		}
		coord2 = y[count-1];
		check_result(coord2);
	}
	cleanup(0);

	return 0;
}

void check_result(int ball_y_pixel) {
	int brick_index;
	char current[4];  // Buffer for displaying the score (adjust size if needed)

	// Map the pixel y-coordinate to the corresponding brick index
	if (ball_y_pixel >= 0 && ball_y_pixel < 240) {
		brick_index = ball_y_pixel / 20;  // Each brick spans 20 pixels in height

		// Increment the score by the brick's value
		current_score += bricks[brick_index].value;

		// Debug output
		// printf("Hit Brick #%d (Character Buffer Y: %d) with value %d. New Score: %d\n", brick_index + 1, bricks[brick_index].y, bricks[brick_index].value, current_score);

		// Update the display with the new score
		sprintf(current, "%d", current_score);  // Convert score to string
		write_text(9, 5, current);  // Display score at position (9,5) on screen
	} else {
		// Out of bounds (no brick hit)
		printf("No brick hit. Ball Y: %d\n", ball_y_pixel);
	}
	if (current_score == target_score) {
		printf("Congratulations. YOU WIN!\n");
	} 
	if (num_attempts == 0) {
		printf("Sorry. You Lose.\n");
	}
}
