#ifndef GAME_H
#define GAME_H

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
// Macros
#define PI 3.14159265358979323846

// Function Prototypes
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
void draw_wall(int x_start, int y_start, short int color);
void draw_mountains(short int color);
void draw_clouds(short int color);
int calc_parabola(int power, int angle);

#endif // GAME_H