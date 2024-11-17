/*
void check_input() {
   int key_fd, sw_fd, hex_fd, sw_state;
	int pointer = 1;
   char key_state[4], hex_state[6], pow[5], ang[5];
	char *ready = "Fire!";
	char buffer[BUFFER_SIZE];
   // Open and read from KEY and SW device files
   key_fd = open("/dev/KEY", O_RDONLY);
   sw_fd = open("/dev/SW", O_RDONLY);
	hex_fd = open("/dev/HEX", O_RDWR);

   if (key_fd != -1 && sw_fd != -1 && hex_fd != -1) {
      read(key_fd, key_state, sizeof(key_state));
      read(sw_fd, &sw_state, sizeof(sw_state));
		read(hex_fd, hex_state, sizeof(hex_state));
		
		// write(hex_fd, "000000", 6);

		update_hex(hex_fd, power, angle);
		pointer = 1;

		while(1) {
			read(sw_fd, &sw_state, sizeof(sw_state));		// read SW state
			// modify power or angle based on pointer
			read(key_fd, key_state, sizeof(key_state));
			read(hex_fd, hex_state, sizeof(hex_state));
			if (pointer == 1) {
				power = sw_state; 	// modify power
			} else {
				angle = sw_state;
			}
			// update HEX display based on current values
			update_hex(hex_fd, power, angle);

			if (key_state[0] & 0x8) {    // KEY3 press (swap)
         	pointer = -pointer;			// flip pointer to other value
			}
			else if (key_state[0] & 0x1) {     // KEY0 press (confirm)
				sprintf(pow, "%d", power);  // Convert integer to string
				sprintf(ang, "%d", angle);  // Convert integer to string
				write_text(7, 10, pow);
				write_text(7, 11, ang);
				write_text(157, 0, ready);
				break;
      	}
			usleep(100000);  // delay for debouncing
		}
      close(key_fd);
      close(sw_fd);
		close(hex_fd);
   }
}

*/