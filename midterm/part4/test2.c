/*
void drawScreen() {
   // Clear only when necessary
   static int prev_x[OBJECTS], prev_y[OBJECTS];
   int i;
   for (i = 0; i < OBJECTS; i++) {
      // Only clear the old position if it's different from the new position
      if (x[i] != prev_x[i] || y[i] != prev_y[i]) {
         fprintf(vga_file, "box %d,%d %d,%d %x\n", prev_x[i] - 1, prev_y[i] - 1, prev_x[i] + 1, prev_y[i] + 1, 0); // Clear previous box
         fflush(vga_file);
      }
      fprintf(vga_file, "box %d,%d %d,%d %x\n", x[i] - 1, y[i] - 1, x[i] + 1, y[i] + 1, colors[i]); // Draw new box
      fflush(vga_file);
      
      prev_x[i] = x[i];  // Update previous positions
      prev_y[i] = y[i];
   }
}
*/
/*
void drawScreen() {
   // Static arrays to hold the previous positions of boxes
   static int prev_x[OBJECTS], prev_y[OBJECTS];
   int i;

   // Clear previous boxes
   for (i = 0; i < OBJECTS; i++) {
      // Clear the previous box only if the position has changed
      if (x[i] != prev_x[i] || y[i] != prev_y[i]) {
         // Clear the previous box
         fprintf(vga_file, "box %d,%d %d,%d %x\n", prev_x[i] - 1, prev_y[i] - 1, prev_x[i] + 1, prev_y[i] + 1, 0); // Clear previous box
         fflush(vga_file);
      }

      // Draw the new box
      fprintf(vga_file, "box %d,%d %d,%d %x\n", x[i] - 1, y[i] - 1, x[i] + 1, y[i] + 1, colors[i]); // Draw new box
      fflush(vga_file);
   }

   // Clear previous lines connecting the boxes
   for (i = 0; i < OBJECTS - 1; i++) {
      // Clear previous line connecting the previous box positions
      fprintf(vga_file, "pixel %d,%d %d,%d %x\n", prev_x[i], prev_y[i], prev_x[i + 1], prev_y[i + 1], 0); // Clear previous line
      fflush(vga_file);
   }

   // Draw new lines connecting the current boxes
   for (i = 0; i < OBJECTS - 1; i++) {
      fprintf(vga_file, "pixel %d,%d %d,%d %x\n", x[i], y[i], x[i + 1], y[i + 1], WHITE); // Draw new line
      fflush(vga_file);
   }

   // Update previous positions
   for (i = 0; i < OBJECTS; i++) {
      prev_x[i] = x[i];
      prev_y[i] = y[i];
   }
}
*/
