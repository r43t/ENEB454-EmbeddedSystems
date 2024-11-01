/* Cannon Game
 * Created by: Reta Gela
 * Date: 7 October 2024
*/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include "game.h"
#include "address_map_arm.h"
#include "interrupt_ID.h"

// Macros
#define VGA_DEVICE "/dev/video"
#define MAX_POINTS 100
#define BUFFER_SIZE 64
#define WALL_HEIGHT 100

// Global Variables
int vga_fd;       						// pointer for vga device file
volatile sig_atomic_t stop = 0;		
volatile int power = 0, angle = 0;	// cannon ball components
char *param1 = "Set Power:"; 
char *param2 = "Set Angle:";
int flag = 0;
int user_angle = 45;						// default cannon angle
int x[MAX_POINTS], y[MAX_POINTS];	// parabola path coordinates
int points = 0;

// Main Function
int main (void) {
   signal(SIGINT, cleanup); // Handle Ctrl+C to stop animation
	
	// Open device file for writing commands
   vga_fd = open("/dev/video", O_WRONLY);
   if (vga_fd == -1) {
      perror("Failed to open VGA device");
      return 1;
   }
	intro();						// Welcome Screen
	drawScreen();				// Initial Screen

	// Wait for interrupt
	while(!stop) {
		check_input();
		draw_cannon(user_angle);
		calc_parabola(power, angle);
		// while (!flag) {
		// 	fly();
		// }
		flag = 0;
		// check_result();
		points++;
	}
	cleanup(0);
	return 0;
}

void intro() 
{
   int i, j, n;
	char buffer[BUFFER_SIZE], char_x = 36, char_y = 30;
	char *msg = "WELCOME";
   int len;
	// Green Screen
   for(i = 0;i < WIDTH;i++) {
      for (j = 0;j < HEIGHT;j++) {
			set_pixel(i, j, GREEN);
      }
   }
   // Welcome message
   write_text(char_x, char_y, msg);

	usleep(4000000); 					// 4 second delay
	write(vga_fd, "erase\n", 6);	// erase text
	write(vga_fd, "clear\n", 6);	// clear screen
}

void update_hex(int fd, int left_val, int right_val) {
	char hex_string[7];

   snprintf(hex_string, sizeof(hex_string), "%02d%02d%02d", left_val / 100, (left_val / 10) % 10, left_val % 10);
   snprintf(hex_string + 3, sizeof(hex_string) - 3, "%02d", right_val); 
   write(fd, hex_string, strlen(hex_string));
}

void check_input() {
   int key_fd, sw_fd, hex_fd, sw_state;
	int pointer = 0;
   char key_state[4], hex_state[6], pow[5], ang[5];
	char *ready = "Fire!";
	char buffer[BUFFER_SIZE];
   // Open and read from KEY and SW device files
   key_fd = open("/dev/KEY", O_RDONLY);
   sw_fd = open("/dev/SW", O_RDONLY);
	hex_fd = open("/dev/HEX", O_RDWR);

   if (key_fd != -1 && sw_fd != -1 && hex_fd != -1) {
      read(key_fd, key_state, sizeof(key_state));
      read(sw_fd, &sw_state, sizeof(sw_state));
		read(hex_fd, hex_state, sizeof(hex_state));

		write_text(0, 20, param1);
		write_text(0, 21, param2);

		update_hex(hex_fd, power, angle);
		pointer = 1;

		while(1) {
			read(sw_fd, &sw_state, sizeof(sw_state));		// read SW state
			// modify power or angle based on pointer
			if (pointer == 0) {
				power = sw_state; 	// modify power
			} else {
				angle = sw_state;
			}
			// update HEX display based on current values
			update_hex(hex_fd, power, angle);

			if (key_state[0] & 0x8) {    // KEY3 press (swap)
         	pointer = 1;			// flip pointer to other value
				if (key_state[0] & 0x1) {     // KEY0 press (confirm)
					sprintf(pow, "%d", power);  // Convert integer to string
					sprintf(ang, "%d", angle);  // Convert integer to string
					write_text(11, 20, pow);
					write_text(11, 21, ang);
					write_text(157, 0, ready);
					break;
      		}
      	}
			usleep(100000);  // delay for debouncing
		}
      close(key_fd);
      close(sw_fd);
		close(hex_fd);
   }
}

void check_result() {
	
} 
// Function to send a pixel command to the VGA device
void set_pixel(int x, int y, short int color) {
	char buffer[BUFFER_SIZE];
   int len;
   // Create command string
   len = snprintf(buffer, BUFFER_SIZE, "pixel %d,%d %x\n", x, y, color);
   write(vga_fd, buffer, len);
}
void write_text(int x, int y, char *string) {
	char buffer[BUFFER_SIZE]; 
	int len;
   // send text to driver
   len = snprintf(buffer, BUFFER_SIZE, "text %d,%d %s\n", x, y, string);
   write(vga_fd, buffer, len);
}
// Function to send a pixel command to the VGA device
void set_ball(int x, int y, int diameter, short int color) {
	char buffer[BUFFER_SIZE];
	int len;
	// Create command string
   len = snprintf(buffer, BUFFER_SIZE, "ball %d,%d %d %x\n", x, y, diameter, color);
   write(vga_fd, buffer, len);
}
// Function to draw the cannon
void draw_cannon(int angle) {
	// Define the length and height of the cannon components
	int barrel_length = 40; // Length of the cannon barrel
	int barrel_height = 10; // Height of the cannon barrel
	int base_height = 15;   // Height of the cannon base
	int x_base = 11, y_base = 229;
	int wheel_radius;
	int i, j, k, x, y;

	// Convert angle from degrees to radians
	double radian_angle = angle * (PI / 180.0);

	// Calculate the cosine and sine for the specified angle
	double cos_angle = cos(radian_angle);
	double sin_angle = sin(radian_angle);

	// Draw the cannon barrel at the specified angle
	for (i = 0; i < barrel_length; i++) {
		// Calculate x and y positions based on the angle
		x = x_base + (int)(i * cos_angle);
		y = y_base - (int)(i * sin_angle);
		set_pixel(x, y, GREEN); // Plot the barrel
	}
	// Draw the cannon base (horizontal line)
	for (j = 0; j < barrel_height; j++) {
		for (k = 0; k < barrel_length; k++) {
			set_pixel(x_base + k, y_base + j, MAGENTA); // Plot the base
		}
	}
	// Draw the cannon wheels (simple circles)
	wheel_radius = 4;
	set_ball(x_base, y_base + barrel_height, wheel_radius, 0); // Left wheel
	set_ball(x_base + barrel_length - 8, y_base + barrel_height, wheel_radius, 0); // Right wheel
}
// Function to draw clouds
void draw_clouds(short int color) {
	int diameter = 20; // Diameter of each circle for the cloud
	int overlap = 10;  // Overlap between circles to make the cloud fluffy

	// First cloud
	set_ball(80, 30, diameter, color);
	set_ball(80 + diameter / 2 + overlap, 30, diameter, color); 
	set_ball(80 - diameter / 2 - overlap, 30, diameter, color); 
	// Second cloud
	set_ball(150, 40, diameter, color);  
	set_ball(150 + diameter / 2 + overlap, 40, diameter, color); 
	set_ball(150 - diameter / 2 - overlap, 40, diameter, color); 
	// Third clound
	set_ball(220, 30, diameter, color);  
	set_ball(220 + diameter / 2 + overlap, 30, diameter, color); 
	set_ball(220 - diameter / 2 - overlap, 30, diameter, color); 
}
// Function to draw mountains
void draw_mountains(short int color) {
	// Define mountain peaks
	int mountain_heights[] = {100, 120, 90, 140, 110}; // Heights of the mountains
	int num_mountains = sizeof(mountain_heights) / sizeof(mountain_heights[0]);
	int mountain_width = 60; // Width of each mountain
	int i, x, y, peak_x, peak_y;

	// Draw the mountains
	for (i = 0; i < num_mountains; i++) {
		peak_x = i * mountain_width; // Base x-coordinate for each mountain
		peak_y = 240 - mountain_heights[i]; // y-coordinate for peak (inverted)

		// Draw the left side of the mountain
		for (x = peak_x; x < peak_x + mountain_width; x++) {
			y = peak_y + (peak_x + mountain_width - x) * (mountain_heights[i]) / mountain_width;
			if (y < 240) {
				set_pixel(x, y, color);
			}
		}

		// Draw the right side of the mountain
		for (x = peak_x + mountain_width; x < peak_x + 2 * mountain_width; x++) {
			y = peak_y + (x - peak_x - mountain_width) * (mountain_heights[i]) / mountain_width;
			if (y < 240) {
				set_pixel(x, y, color);
			}
		}
	}
}

void draw_wall(int x_start, int y_start, short int color) {
	int brick_width = 30;   // Width of each brick
	int brick_height = 10;  // Height of each brick
	int y_end = y_start - WALL_HEIGHT; // Calculate the top y-coordinate of the wall
	int i, row, current_y, offset;

	// Loop through each row of bricks
	for (row = 0; row < WALL_HEIGHT / brick_height; row++) {
		// Calculate the current brick's y position
		current_y = y_start - row * brick_height;

		// Offset for every other row (staggered pattern)
		offset = (row % 2) * (brick_width / 2);

		// Loop through the width of the wall
		for (i = 0; i < brick_width; i++) {
			// Plot the brick pixel if within bounds
			if (current_y >= 0 && current_y < 240) {
				set_pixel(x_start + i + offset, current_y, color);
			}
		}
	}
}

void drawScreen() {
   char buffer[BUFFER_SIZE];  // Buffer for commands
   int i, j, char_x = 0, char_y = 0;
   
   // draw background
	for (j = 0;j < HEIGHT; j++) {
		for (i = 0;i < WIDTH; i++) {
			set_pixel(i, j, 0x87CE); // Set the pixel at (i, j) to grey
		}
	}
   draw_clouds(BLUE);		// Grey clounds
	draw_mountains(WHITE);
	// draw wall
   draw_wall(159, 239, 0xB222);
	// draw cannon
	draw_cannon(user_angle);
	// provide instructions
	instruct();
}

void instruct() {

}
// Function to draw a parabola based on power and angle
int calc_parabola(int power, int angle) {
	int num_of_points = MAX_POINTS;  // Maximum number of points to sample
	float g = 9.81;  // Acceleration due to gravity (m/s²)
	float rad_angle = angle * (PI / 180.0);  // Convert angle to radians
	float v0 = power;  // Initial velocity (power)

	// Calculate the initial velocity components
	float v0x = v0 * cos(rad_angle);
	float v0y = v0 * sin(rad_angle);

	// Calculate time increment to get `num_of_points` evenly spaced points
	float t_step = (float)320 / (num_of_points * v0x);
	int i;
	int count = 0;  // Counter for number of valid points
	int h = 51;     // Constant horizontal starting coordinate
	int k = 204;    // Constant vertical starting coordinate

	// Iterate to calculate each point on the parabola path
	for (i = 0; i < num_of_points; i++) {
		float t = i * t_step;

		// Calculate x and y positions, starting from (h, k)
		int x_pos = h + (int)(v0x * t);  // Horizontal position
		int y_pos = k + (int)(v0y * t - (0.5 * g * t * t));  // Vertical position

		// Adjust y for VGA display and store the point if within bounds
		if (x_pos >= 0 && x_pos < 320 && y_pos >= 0 && y_pos < 240) {
			x[count] = x_pos;
			y[count] = 239 - y_pos;  // Invert y for VGA display coordinates
			count++;
		} else {
			break;  // End calculation if the point is out of bounds
		}

		// Stop early if the point goes out of screen bounds
		if (x[count - 1] >= 319 || y[count - 1] >= 239) {
			break;
		}
	}
	return count;  // Return the number of points added to x[] and y[]
}

void cleanup(int signum) {
   stop = 1;
   if (vga_fd >= 0) {  // Close using vga_fd, not vga_file
      write(vga_fd, "clear\n", 6);
      write(vga_fd, "erase\n", 6);
      close(vga_fd);
   }
}

/*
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

*/