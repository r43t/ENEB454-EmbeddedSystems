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
	count = parabola(power, angle);
	printf("%d", count);

	// while(!stop) {
	// 	check_input();
	// 	draw_cannon(user_angle);
	// 	count = calc_parabola(power, angle);
	// 	// while (!flag) {
	// 	// 	fly();
	// 	// }
	// 	flag = 0;
	// 	// check_result();
	// 	points++;
	// }
	// cleanup(0);

	return 0;
}
// Function to check input
void check_input() {
	int key_fd, sw_fd, hex_fd, sw_state;
	int pointer = 1;
	char key_state[4];
	char *ready = "Fire!";
	power = 0;  // Initialize power and angle
	angle = 0;

	// Open device files
	key_fd = open("/dev/KEY", O_RDONLY);
	sw_fd = open("/dev/SW", O_RDONLY);
	hex_fd = open("/dev/HEX", O_RDWR);

	if (key_fd == -1 || sw_fd == -1 || hex_fd == -1) {
		perror("Failed to open device files");
		if (key_fd != -1) close(key_fd);
		if (sw_fd != -1) close(sw_fd);
		if (hex_fd != -1) close(hex_fd);
		return;
	}

	write(hex_fd, "000000", 6);  // Write initial "000000" to the HEX display

	while (1) {
		// Read current switch state and key state
		char sw_state_str[16];  // Buffer for the hex value as a string
		if (read(sw_fd, sw_state_str, sizeof(sw_state_str) - 1) > 0) {
			sw_state_str[15] = '\0'; // Null-terminate the string
			sscanf(sw_state_str, "%x", &sw_state); // Convert to decimal
		}
		read(key_fd, key_state, sizeof(key_state));

		// Debug read output
		// printf("Switch State: %d\n", sw_state);  // Now prints the decimal value
		// printf("Key State: %s\n", key_state);

		// Update `power` or `angle` based on pointer position
		if (pointer == 1) {
			power = sw_state % 100;  // Limit to 2 digits
		} else {
			angle = sw_state % 100;  // Limit to 2 digits
		}

		// Update HEX display based on the current `power` and `angle` values
		update_hex(hex_fd, power, angle);

		// Check for button press events
		if (key_state[0] & 0x8) {  // KEY3 press (swap)
			pointer = (pointer == 1) ? 2 : 1;  // Toggle between power and angle
		} else if (key_state[0] & 0x1) {  // KEY0 press (confirm)
			// Display final values on the screen
			char pow[5], ang[5];
			sprintf(pow, "%02d", power);
			sprintf(ang, "%02d", angle);
			write_text(7, 10, pow);
			write_text(7, 11, ang);
			write_text(0, 12, ready);
			break;
		}

		usleep(100000);  // Delay for debouncing
	}

	// Close device files
	close(key_fd);
	close(sw_fd);
	close(hex_fd);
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
