/*

#ifndef GAME_H
#define GAME_H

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
#define MAX_POINTS 100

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

//   Function Prototypes
void intro();
void check_input();
void update_hex(int fd, int left_val, int right_val);
void write_text(int x, int y, char *string);
void cleanup(int signum);
void instruct();

void drawScreen();
void set_pixel(int x, int y, short int color);
void set_ball(int x, int y, int diameter, short int color);
void draw_cannon(int angle);
void draw_wall(short int color);
void draw_mountains(short int color);
void draw_clouds(short int color);
int calc_parabola(int power, int angle);

//   Game Mode Handling Functions   
void intro() 
{
   int i, j, n, len;
	char buffer[BUFFER_SIZE], char_x = 36, char_y = 30;
	char *msg = "WELCOME";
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

//     Drawing Functions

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
      if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) {
		   set_pixel(x, y, GREEN); // Plot the barrel
      }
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
//   Function to draw wall
void draw_wall(short int color) {
   int brick_width = 30;               // Width of each brick
   int brick_height = 20;              // Height of each brick
   int x_start = (WIDTH - 1) - brick_width;  // Start 30 pixels from the right
   int i, j, value, row, current_y;
	char string[4];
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
		sprintf(string, "%d", value);  // Convert integer to string
		write_text(75, j, string);
	}
}

//  Command Handling Functions 
// Function to send HEX command
void update_hex(int fd, int left_val, int right_val) {
	char hex_string[7];

   snprintf(hex_string, sizeof(hex_string), "%02d%02d%02d", left_val / 100, (left_val / 10) % 10, left_val % 10);
   snprintf(hex_string + 3, sizeof(hex_string) - 3, "%02d", right_val); 
   write(fd, hex_string, strlen(hex_string));
}
// Function to send a pixel command
void set_pixel(int x, int y, short int color) {
	char buffer[BUFFER_SIZE];
   int len;
   
   if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) {
      len = snprintf(buffer, BUFFER_SIZE, "pixel %d,%d %x\n", x, y, color);
      write(vga_fd, buffer, len);
   }
}
// Function to send text command
void write_text(int x, int y, char *string) {
	char buffer[BUFFER_SIZE]; 
	int len;
   
   len = snprintf(buffer, BUFFER_SIZE, "text %d,%d %s\n", x, y, string);
   write(vga_fd, buffer, len);
}
// Function to send a ball command
void set_ball(int x, int y, int diameter, short int color) {
	char buffer[BUFFER_SIZE];
	int len;
	
   len = snprintf(buffer, BUFFER_SIZE, "ball %d,%d %d %x\n", x, y, diameter, color);
   write(vga_fd, buffer, len);
}

#endif // GAME_H

*/