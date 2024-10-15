#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <signal.h>

#define SCREEN_WIDTH 80
#define SCREEN_HEIGHT 23
#define MAX_OBJECTS 10
#define MIN_OBJECTS 2

#define FPGA_BASE 0xFF200000          // Base address for FPGA peripherals
#define FPGA_SPAN 0x00200000          // Span for FPGA peripherals
#define KEY_BASE 0xFF200050           // Base address for KEYs
#define SW_BASE 0xFF200040            // Base address for SWs

typedef struct {
    int x;
    int y;
    int dx;
    int dy;
} Object;

volatile sig_atomic_t stop;            // Used to exit the program cleanly

// Global variables
Object objects[MAX_OBJECTS];
int num_objects = 5;                   // Starting with 5 objects
int draw_lines = 1;                    // Flag to draw lines
struct timespec animation_time;        // Used to control the animation timing

// Function prototypes
void initialize_objects();
void update_objects();
void draw_objects_and_lines();
void erase_objects_and_lines();
void catchSIGINT(int signum);

// Memory-mapped I/O variables
void *virtual_base;
int fd;
volatile unsigned int *key_ptr;
volatile unsigned int *sw_ptr;

int main() {
    struct sigaction sa;
    int i;
    unsigned int prev_key_value = 0;
    unsigned int prev_sw_value = 0;

    // Set up signal handler to catch SIGINT (Ctrl+C)
    sa.sa_handler = catchSIGINT;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);

    // Open /dev/mem to access physical addresses
    fd = open("/dev/mem", (O_RDWR | O_SYNC));
    if (fd == -1) {
        printf("ERROR: could not open /dev/mem...\n");
        return 1;
    }

    // Map FPGA physical addresses to virtual addresses
    virtual_base = mmap(NULL, FPGA_SPAN, (PROT_READ | PROT_WRITE), MAP_SHARED, fd, FPGA_BASE);
    if (virtual_base == MAP_FAILED) {
        printf("ERROR: mmap() failed...\n");
        close(fd);
        return 1;
    }

    // Get virtual addresses for KEY and SW
    key_ptr = (unsigned int *)(virtual_base + (KEY_BASE - FPGA_BASE));
    sw_ptr = (unsigned int *)(virtual_base + (SW_BASE - FPGA_BASE));

    // Hide the cursor
    printf("\033[?25l");
    fflush(stdout);

    // Initialize animation parameters
    animation_time.tv_sec = 0;
    animation_time.tv_nsec = 200000000; // 0.2 seconds

    // Initialize objects
    initialize_objects();

    // Clear the screen once at the beginning
    printf("\033[2J");

    // Draw initial objects
    draw_objects_and_lines();

    while (!stop) {
        unsigned int key_value;
        unsigned int sw_value;

        // Erase previous objects and lines
        erase_objects_and_lines();

        // Update object positions
        update_objects();

        // Read SW switches to determine whether to draw lines
        sw_value = *sw_ptr;
        if (sw_value != prev_sw_value) {
            if (sw_value != 0) {
                draw_lines = 0;
            } else {
                draw_lines = 1;
            }
            prev_sw_value = sw_value;
        }

        // Read KEYs to adjust speed and object count
        key_value = *key_ptr;

        if (key_value != 0 && key_value != prev_key_value) {
            // Debounce delay
            usleep(200000); // 0.2 seconds

            // Read the KEYs again to confirm
            key_value = *key_ptr;

            if (key_value & 0x1) { // KEY0 pressed
                // Increase speed (decrease delay)
                if (animation_time.tv_nsec > 100000000) {
                    animation_time.tv_nsec -= 100000000; // Decrease by 0.1 seconds
                } else if (animation_time.tv_nsec > 10000000) {
                    animation_time.tv_nsec -= 10000000; // Decrease by 10 ms
                }
            }
            if (key_value & 0x2) { // KEY1 pressed
                // Decrease speed (increase delay)
                if (animation_time.tv_nsec < 900000000) {
                    animation_time.tv_nsec += 100000000; // Increase by 0.1 seconds
                } else if (animation_time.tv_nsec < 990000000) {
                    animation_time.tv_nsec += 10000000; // Increase by 10 ms
                }
            }
            if (key_value & 0x4) { // KEY2 pressed
                // Increase number of objects by one
                if (num_objects < MAX_OBJECTS) {
                    num_objects++;
                    // Initialize the new object
                    objects[num_objects - 1].x = rand() % SCREEN_WIDTH;
                    objects[num_objects - 1].y = rand() % SCREEN_HEIGHT;
                    objects[num_objects - 1].dx = (rand() % 2) ? 1 : -1;
                    objects[num_objects - 1].dy = (rand() % 2) ? 1 : -1;
                }
            }
            if (key_value & 0x8) { // KEY3 pressed
                // Decrease number of objects by one
                if (num_objects > MIN_OBJECTS) {
                    num_objects--;
                }
            }

            prev_key_value = key_value;
        } else {
            // No key pressed or same key pressed, reset prev_key_value
            prev_key_value = 0;
        }

        // Draw updated objects and lines
        draw_objects_and_lines();

        // Sleep for the specified delay
        nanosleep(&animation_time, NULL);
    }

    // Show the cursor before exiting
    printf("\033[?25h");
    fflush(stdout);

    // Unmap the memory and close /dev/mem
    if (munmap(virtual_base, FPGA_SPAN) != 0) {
        printf("ERROR: munmap() failed...\n");
    }
    close(fd);

    return 0;
}

/* Signal handler for SIGINT to allow clean exit */
void catchSIGINT(int signum) {
    stop = 1;
}

/* Function to initialize the objects */
void initialize_objects() {
    int i;
    srand(time(NULL)); // Seed the random number generator
    for (i = 0; i < MAX_OBJECTS; i++) {
        objects[i].x = rand() % SCREEN_WIDTH;
        objects[i].y = rand() % SCREEN_HEIGHT;
        objects[i].dx = (rand() % 2) ? 1 : -1;
        objects[i].dy = (rand() % 2) ? 1 : -1;
    }
}

/* Function to update object positions and handle bouncing */
void update_objects() {
    int i;
    for (i = 0; i < num_objects; i++) {
        // Update position
        objects[i].x += objects[i].dx;
        objects[i].y += objects[i].dy;

        // Bounce off walls
        if (objects[i].x <= 0 || objects[i].x >= SCREEN_WIDTH - 1) {
            objects[i].dx *= -1;
            // Correct position if out of bounds
            if (objects[i].x < 0) objects[i].x = 0;
            if (objects[i].x > SCREEN_WIDTH - 1) objects[i].x = SCREEN_WIDTH - 1;
        }
        if (objects[i].y <= 0 || objects[i].y >= SCREEN_HEIGHT - 1) {
            objects[i].dy *= -1;
            // Correct position if out of bounds
            if (objects[i].y < 0) objects[i].y = 0;
            if (objects[i].y > SCREEN_HEIGHT - 1) objects[i].y = SCREEN_HEIGHT - 1;
        }
    }
}

/* Function to draw the objects and connecting lines */
void draw_objects_and_lines() {
    int i;
    char command[32];

    // Draw lines connecting the objects
    if (draw_lines && num_objects >= 2) {
        for (i = 0; i < num_objects - 1; i++) {
            // Draw line between objects[i] and objects[i + 1]
            draw_line(objects[i].x, objects[i].y, objects[i + 1].x, objects[i + 1].y);
        }
        // Draw the last line connecting the last object to the first one to form a loop
        draw_line(objects[num_objects - 1].x, objects[num_objects - 1].y, objects[0].x, objects[0].y);
    }

    // Draw the objects
    for (i = 0; i < num_objects; i++) {
        // Move cursor to object's position
        snprintf(command, sizeof(command), "\033[%d;%dH", SCREEN_HEIGHT - objects[i].y, objects[i].x + 1);
        printf("%s", command);
        // Set color
        printf("\033[%dm", 31 + (i % 7)); // Cycle through colors
        // Draw character
        putchar('*');
        // Reset color
        printf("\033[0m");
    }
    fflush(stdout);
}

/* Function to erase the objects and connecting lines */
void erase_objects_and_lines() {
    int i;
    char command[32];

    // Erase lines connecting the objects
    if (draw_lines && num_objects >= 2) {
        for (i = 0; i < num_objects - 1; i++) {
            // Erase line between objects[i] and objects[i + 1]
            erase_line(objects[i].x, objects[i].y, objects[i + 1].x, objects[i + 1].y);
        }
        // Erase the last line connecting the last object to the first one
        erase_line(objects[num_objects - 1].x, objects[num_objects - 1].y, objects[0].x, objects[0].y);
    }

    // Erase the objects
    for (i = 0; i < num_objects; i++) {
        // Move cursor to object's previous position
        snprintf(command, sizeof(command), "\033[%d;%dH", SCREEN_HEIGHT - objects[i].y, objects[i].x + 1);
        printf("%s ", command); // Erase with space
    }
    fflush(stdout);
}

/* Function to draw a line between two points */
void draw_line(int x0, int y0, int x1, int y1) {
    int is_steep = abs(y1 - y0) > abs(x1 - x0);
    int swapped = 0;
    int deltax, deltay, error, y_step, y, x, x_start, x_end;
    int xi, yi;
    char command[32];

    if (is_steep) {
        // Swap x and y
        swap_int(&x0, &y0);
        swap_int(&x1, &y1);
    }

    if (x0 > x1) {
        swap_int(&x0, &x1);
        swap_int(&y0, &y1);
        swapped = 1;
    }

    deltax = x1 - x0;
    deltay = abs(y1 - y0);
    error = deltax / 2;
    y = y0;
    y_step = (y0 < y1) ? 1 : -1;

    for (x = x0; x <= x1; x++) {
        if (is_steep) {
            xi = y;
            yi = x;
        } else {
            xi = x;
            yi = y;
        }
        snprintf(command, sizeof(command), "\033[%d;%dH", SCREEN_HEIGHT - yi, xi + 1);
        printf("%s*", command);
        error -= deltay;
        if (error < 0) {
            y += y_step;
            error += deltax;
        }
    }
}

/* Function to erase a line between two points */
void erase_line(int x0, int y0, int x1, int y1) {
    int is_steep = abs(y1 - y0) > abs(x1 - x0);
    int swapped = 0;
    int deltax, deltay, error, y_step, y, x, x_start, x_end;
    int xi, yi;
    char command[32];

    if (is_steep) {
        // Swap x and y
        swap_int(&x0, &y0);
        swap_int(&x1, &y1);
    }

    if (x0 > x1) {
        swap_int(&x0, &x1);
        swap_int(&y0, &y1);
        swapped = 1;
    }

    deltax = x1 - x0;
    deltay = abs(y1 - y0);
    error = deltax / 2;
    y = y0;
    y_step = (y0 < y1) ? 1 : -1;

    for (x = x0; x <= x1; x++) {
        if (is_steep) {
            xi = y;
            yi = x;
        } else {
            xi = x;
            yi = y;
        }
        snprintf(command, sizeof(command), "\033[%d;%dH", SCREEN_HEIGHT - yi, xi + 1);
        printf("%s ", command); // Erase with space
        error -= deltay;
        if (error < 0) {
            y += y_step;
            error += deltax;
        }
    }
}

/* Swap function for integers */
void swap_int(int* a, int* b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}