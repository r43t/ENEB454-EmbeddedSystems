#ifndef DRAW_H
#define DRAW_H

#include <stddef.h>
#include <time.h>
#include "game.h"
#include "image.h"

// Screen specs
#define WIDTH 320   // Screen width
#define HEIGHT 240  // Screen height
#define CHAR_COLS 80
#define CHAR_ROWS 60

// Colors
#define RED 0xF800
#define GREEN 0x003F
#define YELLOW 0xFFFF
#define CYAN 0x3FFF
#define WHITE 0xFFFF
#define BLUE 0x001F
#define MAGENTA 0x1F1F

// Other
#define PI 3.14159265358979323846
#define BUFFER_SIZE 64
#define WALL_HEIGHT 239
#define CANNON_WIDTH 50
#define CANNON_HEIGHT 50

#define MAX_BRICKS (HEIGHT / 20) + 1  // Maximum number of bricks

// Structure to hold brick data (random value and position)
typedef struct {
   int x, y;      // Position of the brick (top-left corner)
   int value;     // Random value stored for the brick
} Brick;

// Array to store all the bricks' data
Brick bricks[MAX_BRICKS];
int brick_count = 0;  // Number of bricks added to the array

// Global Variables
int user_angle = 45;						// default cannon angle
int target_score;
int ball_radius = 6;
int h, k;                   // Starting point of the ball

/*   Function Prototypes   */
void drawScreen();
void draw_cannon(int angle);
void erase_cannon();
void draw_wall(short int color);
void draw_mountains(short int color);
void draw_clouds(short int color);

/*     Drawing Functions     */
// Function to draw initial screen layout
void drawScreen() {
   char buffer[BUFFER_SIZE];  // Buffer for commands
   int i, j, char_x = 0, char_y = 0;
	char pow[7] = "Power: ";
	char ang[7] = "Angle: ";
   
   // draw background
	for (j = 0;j < HEIGHT; j++) {
		for (i = 0;i < WIDTH; i++) {
			set_pixel(i, j, CYAN);	// Set the pixel at (i, j) to grey
		}
	}
	write_text(0,10, pow); 
	write_text(0,11, ang);
   draw_wall(RED);
	draw_cannon(user_angle);
}

// Function to draw cannon
void draw_cannon(int angle) {
	// Define dimensions of cannon components
	int barrel_length = 40;     // Length of the cannon barrel
	int barrel_height = 10;     // Height of the cannon barrel
	int base_width = 40;        // Width of the triangle base
	int base_height = 15;       // Height of the triangle base
	int wheel_radius = 4;       // Radius of the wheel
	int ball_radius = 6;        // Radius of the ball
	int i, j, x, y, u;
	int x_start, x_end;

	// Define the position of the triangle base to dynamically align with the barrel
	int x_base = 11, y_base = 229; // Starting point for the barrel

	// Convert angle from degrees to radians
	double radian_angle = angle * (PI / 180.0);

	// Calculate the cosine and sine for the specified angle
	double cos_angle = cos(radian_angle);
	double sin_angle = sin(radian_angle);

	// Adjust the starting position of the triangle apex to connect with the barrel
	int base_center_x = x_base + (int)(barrel_height / 2 * sin_angle);
	int base_center_y = y_base + (int)(barrel_height / 2 * cos_angle);

	// Draw the cannon barrel as a filled rectangle at the specified angle
	for (i = 0; i < barrel_length; i++) {
		for (j = -barrel_height / 2; j <= barrel_height / 2; j++) {
			// Calculate x and y positions for each pixel in the barrel rectangle
			x = x_base + (int)(i * cos_angle) - (int)(j * sin_angle);
			y = y_base - (int)(i * sin_angle) - (int)(j * cos_angle);
			
			// Ensure the pixel is within screen bounds before plotting
			if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) {
					set_pixel(x, y, GREEN); // Plot the barrel
			}
		}
	}
	// Calculate the center of the end of the barrel
	int barrel_end_x = x_base + (int)(barrel_length * cos_angle);
	int barrel_end_y = y_base - (int)(barrel_length * sin_angle); // Consistent y-axis

	// Calculate the starting point for the ball 10 pixels away from the barrel mouth
	int launch_offset = 10 + ball_radius; // Total offset from the barrel mouth

	// Corrected calculation for (h, k) using barrel_end coordinates
	h = barrel_end_x + (int)(launch_offset * cos_angle);
	k = barrel_end_y - (int)(launch_offset * sin_angle);

	// Draw the cannon base as an upward-pointing filled isosceles triangle, apex at base_center
	for (j = 0; j < base_height; j++) {
		// Calculate the horizontal span for the current row of the triangle, expanding downwards
		x_start = base_center_x - ((base_width / 2) * j) / base_height;
		x_end = base_center_x + ((base_width / 2) * j) / base_height;

		// Draw a horizontal line for the current row of the triangle
		for (u = x_start; u <= x_end; u++) {
			// Ensure the pixel is within screen bounds before plotting
			if (u >= 0 && u < WIDTH && (base_center_y + j) >= 0 && (base_center_y + j) < HEIGHT) {
					set_pixel(u, base_center_y + j, MAGENTA); // Plot the base
			}
		}
	}
}
void erase_cannon() 
{
	int i, j;
	for (i = 0; i <= 50; i++) {
		for (j = 180; j < 240; j++) {
			set_pixel(i, j, CYAN);
		}
	}
}

// Function to draw clouds
void draw_clouds(short int color) {
	int diameter = 20; // Diameter of each circle for the cloud
	int overlap = 5;  // Overlap between circles to make the cloud fluffy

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
	int i, x, y, peak_x, peak_y, tip_start_y, fill_y;

	// Draw the mountains
	for (i = 0; i < num_mountains; i++) {
		peak_x = i * mountain_width;           // Base x-coordinate for each mountain
		peak_y = 240 - mountain_heights[i];     // y-coordinate for peak (inverted)
		tip_start_y = peak_y + 20;              // Start of the tip (20 pixels below peak)

		// Draw the left side of the mountain
		for (x = peak_x; x < peak_x + mountain_width; x++) {
			y = peak_y + (peak_x + mountain_width - x) * (mountain_heights[i]) / mountain_width;
			if (y < 240) {
					// Fill white for the tip region
					if (y >= peak_y && y <= tip_start_y) {
						for (fill_y = y; fill_y <= tip_start_y; fill_y++) {
							set_pixel(x, fill_y, WHITE); // Fill top 20 pixels with white
						}
					} else {
						set_pixel(x, y, color); // Paint the rest of the mountain with given color
					}
			}
		}
		// Draw the right side of the mountain
		for (x = peak_x + mountain_width; x < peak_x + 2 * mountain_width; x++) {
			y = peak_y + (x - peak_x - mountain_width) * (mountain_heights[i]) / mountain_width;
			if (y < 240) {
				// Fill white for the tip region
				if (y >= peak_y && y <= tip_start_y) {
					for (fill_y = y; fill_y <= tip_start_y; fill_y++) {
						set_pixel(x, fill_y, WHITE); // Fill top 20 pixels with white
					}
				} else {
					set_pixel(x, y, color); // Paint the rest of the mountain with given color
				}
			}
		}
	}
}
//   Function to draw wall
void draw_wall(short int color) {
   int brick_width = 30;               // Width of each brick
   int brick_height = 20;              // Height of each brick
   int x_start = (WIDTH - 1) - brick_width;  // Start 30 pixels from the right
   int i, j, value, row, current_y;
	char string[4], target[4];
	
   srand(time(NULL));  						// Seed the random number generator
	
   for (i = 289; i < WIDTH; i++) {
		for (j = 0;j < HEIGHT; j++) {
			set_pixel(i, j, color);
		}
   }
   // Loop through each row of bricks to cover the full screen height (y = 0 to y = 239)
   for (row = 0; row < 240 / brick_height; row++) {
      // Calculate the current brick's y position
      current_y = 239 - row * brick_height;

      for (i = 0; i < brick_width; i++) {
         // Plot the brick pixel if within bounds
         if (current_y >= 0 && current_y < 240 && x_start + i < WIDTH) {
            set_pixel(x_start + i, current_y, WHITE);
         }
      }
   }
	for (j = 2;j < 59; j+=5) {
		value = rand() % 20;
      bricks[brick_count].x = 75;         // Store x position
      bricks[brick_count].y = j;          // Store y position
      bricks[brick_count].value = value;  // Store random value
      brick_count++;                      // increment brick count

		sprintf(string, "%d", value);  // Convert integer to string
		write_text(75, j, string);
	}
	write_text(0,7, "target: ");
	target_score = rand() % 50;
	sprintf(target, "%d", target_score);  // Convert integer to string
	write_text(8, 7, target);
}

#endif // DRAW_H
