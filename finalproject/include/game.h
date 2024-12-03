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

// Other
#define PI 3.14159265358979323846
#define BUFFER_SIZE 64
#define WALL_HEIGHT 239
#define MAX_POINTS 1000
#define SCALE_FACTOR 0.1

// Global Variables
int vga_fd;       						// pointer for vga device file
volatile sig_atomic_t stop = 0;
int power, angle;							// cannon ball components
int flag;
int x[MAX_POINTS], y[MAX_POINTS];	// parabola path coordinates
int count = 0;

/*   Function Prototypes   */
void intro();
void check_input();
void update_hex(int fd, int left_val, int right_val);
void write_text(int x, int y, char * string);
void cleanup(int signum);

void set_pixel(int x, int y, short int color);
void set_ball(int x, int y, int diameter, short int color);
void parabola(int power, int angle);
void check_result(int y);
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
	usleep(3000000); 						// 4 second delay
	write(vga_fd, "erase\n", 6);		// erase text
	write(vga_fd, "clear\n", 6);		// clear screen
}
// Function to draw a parabola using power and angle
void parabola(int power, int angle) 
{
	int i;  // Number of valid points
	const float g = 9.81 * 0.005;  // Scaled gravity for VGA screen
	const float x_scale = 1.0;     // Horizontal scaling factor
	const float y_scale = 1.0;     // Vertical scaling factor
	const float time_step = 0.01;  // Smaller fixed time increment

	float rad_angle = angle * (PI / 180.0);  // Convert angle to radians

	// Scale power to velocity range
	float v0 = (float)power * 4.0;  // Adjust scaling factor as needed

	// Initial velocity components
	float v0x = v0 * cos(rad_angle);
	float v0y = v0 * sin(rad_angle);

	// Total flight time calculation
	float total_time = (2 * v0y) / g;

	// Start time and position
	float t = 0.0;
	float x_pos = h;
	float y_pos = k;

	// Reset global count
	count = 0;

	while (t <= total_time) {
		// Calculate x and y positions
		x_pos = h + (v0x * t * x_scale);
		y_pos = k - ((v0y * t - (0.5 * g * t * t)) * y_scale);  // Invert y-coordinates

		// Store the point if within bounds
		if (x_pos >= 0 && x_pos < WIDTH-33 && y_pos >= 0 && y_pos < HEIGHT) {
			x[count] = (int)x_pos;  // Store x-coordinate
			y[count] = (int)y_pos;  // Store y-coordinate
			count++;
		}

		// Increment time by a fixed step
		t += time_step;

		// Stop if all points are out of bounds
		if (x_pos >= WIDTH || y_pos >= HEIGHT) {
			break;
		}
	}

	// Debug: Output number of valid points and trajectory details
	// printf("Generated %d points for the parabola.\n", count);
	// for (i = 0; i < count; i++) {
	// 	printf("Point %d: x = %d, y = %d\n", i, x[i], y[i]);
	// }
}

// Function to launch ball
void fly_ball()
{
	char buffer[BUFFER_SIZE];
	int i;

	for (i = 0; i < count - 1; i++) {  // Stop at count-1 to avoid out-of-bounds
		// Check if the current and next positions are within bounds
		if ((x[i] >= 0 && x[i] < WIDTH) && (y[i] >= 0 && y[i] < HEIGHT) && (x[i+1] >= 0 && x[i+1] < WIDTH) && (y[i+1] >= 0 && y[i+1] < HEIGHT)) {
			// Draw the new ball
			snprintf(buffer, sizeof(buffer), "ball %d,%d %d %hx", x[i+1], y[i+1], ball_radius, 0);
			write(vga_fd, buffer, strlen(buffer));
			usleep(10000);				// Delay for smooth animation
			// Clear the previous ball
			snprintf(buffer, sizeof(buffer), "ball %d,%d %d %hx", x[i], y[i], ball_radius, CYAN);
			write(vga_fd, buffer, strlen(buffer));
		} else {
			// Log out-of-bounds for debugging
			printf("Out of bounds: x = %d, y = %d\n", x[i+1], y[i+1]);
		}
	}

	flag = 0;
}

/*  User Input Handling Functions  */

// Function to check SW and KEY inputs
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
			user_angle = angle;
			break;
		}

		usleep(100000);  // Delay for debouncing
	}

	// Close device files
	close(key_fd);
	close(sw_fd);
	close(hex_fd);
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
