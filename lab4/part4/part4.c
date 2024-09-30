#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define MAX_QUESTIONS 100

int main() {
   int fd_stopwatch, fd_key, fd_sw;
   char buffer[16];
   int correct_answers = 0;
   int total_time = 0;
   int start_time = 60; // Default time
   int i;
   // Initialize device files
   fd_stopwatch = open("/dev/stopwatch", O_RDWR);
   fd_key = open("/dev/KEY", O_RDONLY);
   fd_sw = open("/dev/SW", O_RDONLY);

   if (fd_stopwatch < 0 || fd_key < 0 || fd_sw < 0) {
      printf("Error opening device files\n");
      return -1;
   }

   // Display message to set stopwatch time
   printf("Set stopwatch if desired. Press KEY0 to start.\n");

   // Let the user set the stopwatch time using switches and keys
   // (code from Part III will handle this part)

   // Start the game when KEY0 is pressed
   while (1) {
      read(fd_key, buffer, sizeof(buffer)); // Poll for KEY0 press
      if (buffer[0] & 0x01) { // Check if KEY0 is pressed
         break;
      }
   }

   // Game begins
   printf("Game started!\n");

   // Question loop
   for (i = 0; i < MAX_QUESTIONS; i++) {
      int num1 = rand() % 100; // Random number between 0 and 99
      int num2 = rand() % 100; // Random number between 0 and 99
      int user_answer = 0, correct_answer = num1 + num2;

      printf("%d + %d = ", num1, num2);
      while (1) {
         // Read user input for the answer
         scanf("%d", &user_answer);

         // Check if the answer is correct
         if (user_answer == correct_answer) {
               correct_answers++;
               break; // Move to the next question
         } else {
               printf("Try again: ");
         }

         // Check if the time expired
         lseek(fd_stopwatch, 0, SEEK_SET);
         read(fd_stopwatch, buffer, sizeof(buffer));
         if (strcmp(buffer, "00:00:00") == 0) {
               printf("Time expired!\n");
               goto end_game;
         }
      }

      // Reset stopwatch for the next question
      write(fd_stopwatch, "reset", 5);
   }

end_game:
   printf("You answered %d questions correctly.\n", correct_answers);
   // Close device files
   close(fd_stopwatch);
   close(fd_key);
   close(fd_sw);

   return 0;
}
