#ifndef GAME_H
#define GAME_H

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <math.h>

#include "draw.h"

// Screen specs
#define WIDTH 320   // Screen width
#define HEIGHT 240  // Screen height
#define CHAR_COLS 80
#define CHAR_ROWS 60

// Colors
#define RED 0xF800
#define GREEN 0x001F
#define YELLOW 0xFFFF
#define CYAN 0x3FFF
#define WHITE 0xFFFF
#define BLUE 0x003F
#define MAGENTA 0x1F1F

// Other
#define PI 3.14159265358979323846
#define BUFFER_SIZE 64
#define WALL_HEIGHT 239
#define MAX_POINTS 1000

// Global Variables
int vga_fd;       						// pointer for vga device file
volatile sig_atomic_t stop = 0;
int power = 0, angle = 0;				// cannon ball components
char *param1 = "Set Power:";
char *param2 = "Set Angle:";
int flag = 0;
int x[MAX_POINTS], y[MAX_POINTS];	// parabola path coordinates
int count = 0;

/*   Function Prototypes   */
void intro();
void check_input();
void update_hex(int fd, int left_val, int right_val);
void write_text(int x, int y, char *string);
void cleanup(int signum);

void set_pixel(int x, int y, short int color);
void set_ball(int x, int y, int diameter, short int color);
int parabola(int power, int angle);
void check_result(int x, int y);
void fly_ball();

/*   Game Mode Functions   */
void intro() 
{
   int i, j, n, len;
	char buffer[BUFFER_SIZE], char_x = 33, char_y = 30;
	char *msg = "CANNONBALL";
	// Blue Screen
   for(i = 0;i < WIDTH;i++) {
      for (j = 0;j < HEIGHT;j++) {
			set_pixel(i, j, BLUE);
      }
   }
   write_text(char_x, char_y, msg);	// Welcome message
	usleep(4000000); 						// 4 second delay
	write(vga_fd, "erase\n", 6);		// erase text
	write(vga_fd, "clear\n", 6);		// clear screen
}
// Function to draw a parabola based on power and angle
int parabola(int power, int angle) 
{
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
	int h = barrel_end_x;     // Constant horizontal starting coordinate (end of the barrel)
	int k = barrel_end_y;    // Constant vertical starting coordinate (end of the barrel)

	int ball_radius = 5; // Assuming the ball has a radius of 5 pixels (you can adjust this)
	k -= ball_radius;    // Adjust the vertical position to start at the center of the ball (half protruding out)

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
// Function to launch ball
void fly_ball()
{
	char buffer[BUFFER_SIZE];
	int i;
	
	for (i = 0;i < count; i++) {
		snprintf(buffer, sizeof(buffer), "ball %d,%d %d %hx", x[i], y[i], ball_radius, CYAN);
		write(vga_fd, buffer, sizeof(buffer));
		usleep(300000);
		snprintf(buffer, sizeof(buffer), "ball %d,%d %d %hx", x[i+1], y[i+1], ball_radius, 0);
		write(vga_fd, buffer, sizeof(buffer));
	}
}

/*  Command Handling Functions  */

// Function to send HEX command
void update_hex(int fd, int power, int angle) 
{
	char hex_string[7];  // Buffer for 6 characters + null terminator

	// Clamp values of power and angle to fit within [0, 999]
	if (power < 0) power = 0;
	if (power > 99) power = 99;
	if (angle < 0) angle = 0;
	if (angle > 99) angle = 99;

	// Format `power` and `angle` as two-digit values with zero padding
   snprintf(hex_string, sizeof(hex_string), "%02d00%02d", power, angle);

	// Write the formatted string to the HEX display
	write(fd, hex_string, 6);  // Ensure we write only the 6 characters
}
// Function to send a "pixel" command
void set_pixel(int x, int y, short int color) 
{
	char buffer[BUFFER_SIZE];
   int len;
   
   if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) {
      len = snprintf(buffer, BUFFER_SIZE, "pixel %d,%d %x\n", x, y, color);
      write(vga_fd, buffer, len);
   }
}
// Function to send "text" command
void write_text(int x, int y, char *string) 
{
	char buffer[BUFFER_SIZE]; 
	int len;
   
   len = snprintf(buffer, BUFFER_SIZE, "text %d,%d %s\n", x, y, string);
   write(vga_fd, buffer, len);
}
// Function to send "ball" command
void set_ball(int x, int y, int diameter, short int color) 
{
	char buffer[BUFFER_SIZE];
	int len;
	
   len = snprintf(buffer, BUFFER_SIZE, "ball %d,%d %d %x\n", x, y, diameter, color);
   write(vga_fd, buffer, len);
}

void cleanup(int signum) 
{
   stop = 1;
   if (vga_fd >= 0) {  
      write(vga_fd, "clear\n", 6);
      write(vga_fd, "erase\n", 6);
      close(vga_fd);
   }
}

#endif // GAME_H
