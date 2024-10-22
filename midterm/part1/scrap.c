/*
void plot_pixel(int x, int y, short int color) 
{
	if (x >= 0 && x < resolution_x && y >= 0 && y < resolution_y) {
		volatile int *pixel_address = (volatile int *)(pixel_buffer + (y * resolution_x + x));
		*pixel_address = color;
	} else {
		printk(KERN_ERR "Attempted to plot pixel out of bounds: (%d, %d)\n", x, y);
	}
}

void plot_pixel(int x, int y, short int color) 
{
   int scaled_x, scaled_y;
   
   // Ensure the coordinates are within the 320x240 buffer range
   if (x >= 0 && x < resolution_x && y >= 0 && y < resolution_y) {
      // Replicate each pixel to 2x2 pixels on the 640x480 display
      for (scaled_x = 2 * x; scaled_x < 2 * x + 2; scaled_x++) {
         for (scaled_y = 2 * y; scaled_y < 2 * y + 2; scaled_y++) {
               // Check if the scaled coordinates are within the bounds of the 640x480 display
               if (scaled_x >= 0 && scaled_x < 640 && scaled_y >= 0 && scaled_y < 480) {
                  volatile short int *pixel_address = (volatile short int *)(pixel_buffer + (scaled_y * 640 + scaled_x) * sizeof(short int));
                  *pixel_address = color;
               }
         }
      }
   } else {
      printk(KERN_ERR "Attempted to plot pixel out of bounds: (%d, %d)\n", x, y);
   }
}


*/