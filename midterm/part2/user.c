#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

#define VGA_DEVICE "/dev/video"
#define RED 0xF800
#define BLUE 0x001F
#define YELLOW 0xFFE0
#define GREEN 0x07E0
#define WHITE 0xFFFF
#define BUFFER_SIZE 128
int vga_fd;

// Function to send a pixel command to the VGA device
void set_pixel(int x1, int y1, int x2, int y2, unsigned int color) {
   FILE *vga_file = fopen(VGA_DEVICE, "w");
   char buffer[BUFFER_SIZE];
   int len;

   // Create command string
   len = snprintf(buffer, BUFFER_SIZE, "line %d,%d %d,%d %x\n", x1, y1, x2, y2, color);
   write(vga_fd, buffer, len);
}

int main() 
{
   // Open device file for writing commands
   vga_fd = open("/dev/video", O_WRONLY);
   if (vga_fd < 0) {
      perror("Failed to open VGA device");
      return 1;
   }
   // Clear the screen first
   write(vga_fd, "clear\n", 6);

   // Fill the VGA screen with the specified color
   set_pixel(0,0,100,100, BLUE); 
   set_pixel(17,178,300,19, RED); 
   set_pixel(15,100,219,33, YELLOW); 
   set_pixel(30,90,111,200, GREEN); 
   set_pixel(4,10,4,200, WHITE); 

   printf("Filled the screen with 5 lines\n");
   return 0;
}
