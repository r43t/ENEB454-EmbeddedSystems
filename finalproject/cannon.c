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

// Global Variables and Macros
#define VGA_DEVICE "/dev/video"


// Function Prototypes
void plot_background(char color, char c);
void draw_parabola(int h, int k, int p, int max_width);
void plot_pixel(int x, int y);
void set_pixel(int x, int y, unsigned int color);

// Main Function
int main (void) 
{
   
   



}

void plot_background(char color, char c) 
{
   
}

// Function to send a pixel command to the VGA device
void set_pixel(int x, int y, unsigned int color) {
    FILE *vga_file = fopen(VGA_DEVICE, "w");
    if (vga_file == NULL) {
        perror("Failed to open VGA device");
        exit(EXIT_FAILURE);
    }

    // Create command string
    fprintf(vga_file, "pixel %d,%d 0x%06X\n", x, y, color);
    fclose(vga_file);
}

// Function to draw a parabola based on power and angle
void draw_parabola(int h, int k, float power, float angle, int max_width)
{
    float g = 9.81;  // Acceleration of gravity (m/s²)
    float rad_angle = angle * (M_PI / 180.0);  // Convert angle to radians
    float v0 = power;  // Initial velocity (power)
    
    // Calculate the initial velocity components
    float v0x = v0 * cos(rad_angle);
    float v0y = v0 * sin(rad_angle);
    
    // Iterate over time to calculate the projectile's path
    for (int t = 0; t <= max_width; t++)
    {
        // Calculate x and y positions
        int x = h + (int)(v0x * t);  // Horizontal position
        int y = k + (int)(v0y * t - (0.5 * g * t * t));  // Vertical position
        
        // Only plot if y is non-negative
        if (y >= 0)
        {
            plot_point(x, y);
        }
    }
}
