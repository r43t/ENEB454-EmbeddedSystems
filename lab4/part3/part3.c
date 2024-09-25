#include <stdio.h>
#include <signal.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#define BUFFER_LEN 16
#define DECIMAL_LEN 6

volatile sig_atomic_t stop;
void catchSIGINT(int signum){
    stop = 1;
}

int main(){
   // define variables
   int sw_fd, key_fd, ledr_fd, hex_fd, stopwatch_fd;
   char buffer[BUFFER_LEN];
   unsigned int sw_val = 0, total_sum = 0, key_val = 0, last_key_val = 0;
   ssize_t bytes_read;
   unsigned int key_val = 0, last_key_val = 0;
   char sum_string[DECIMAL_LEN + 1];

   // Open the necessary device files
   if ((stopwatch_fd = open("/dev/stopwatch", O_WRONLY)) == -1) {
      perror("Failed to open /dev/stopwatch");
      return -1;
   }
   if ((sw_fd = open("/dev/SW", O_RDONLY)) == -1) {
      perror("Failed to open /dev/SW");
      return -1;
   }
   if ((key_fd = open("/dev/KEY", O_RDONLY)) == -1) {
      perror("Failed to open /dev/KEY");
      close(sw_fd);
      return -1;
   }
   if ((ledr_fd = open("/dev/LEDR", O_WRONLY)) == -1) {
      perror("Failed to open /dev/LEDR");
      close(sw_fd);
      close(key_fd);
      return -1;
   }
   if ((hex_fd = open("/dev/HEX", O_WRONLY)) == -1) {
      perror("Failed to open /dev/HEX");
      close(sw_fd);
      close(key_fd);
      close(ledr_fd);
      return -1;
   }
   printf("Waiting for KEY press...\n");
   while (1) {
      // Reset the file pointer for the key device
      lseek(key_fd, 0, SEEK_SET);
      bytes_read = read(key_fd, buffer, sizeof(buffer));

      if (bytes_read > 0) {
         key_val = strtol(buffer, NULL, 16);

         // check if KEY has been pressed
         if (key_val != last_key_val) {
            // Determine which key is pressed
            
         }

   }

}
int read_SW (void) {
   int DD;
   // Capture switch value
   lseek(sw_fd, 0, SEEK_SET);
   bytes_read = read(sw_fd, buffer, sizeof(buffer));
      if (bytes_read > 0) {
         sw_val = strtol(buffer, NULL, 16);
         // check which key has been pressed
         if (key_val & 0x1) {
               printf("KEY0 pressed\n");
               
            } else if (key_val & 0x2) {
               printf("KEY1 pressed\n");
            } else if (key_val & 0x4) {
               printf("KEY2 pressed\n");
            } else if (key_val & 0x8) {
               printf("KEY3 pressed\n");
            }
         
         // Format the switch value
         


}
