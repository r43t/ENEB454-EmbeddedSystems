# Cannon Ball Wall: A cannon ball game played on a VGA display via a DE1-SoC Development Board
Cannon Wall is a projectile-based game that involves users entering power and angle values via a DE1-SoC board to launch balls at a red brick wall of randomly numbered bricks. The user must reach a randomly generated target score within 5 attempts or else they lose.    

## Introduction
This project is designed to satisfy the requirements of the final assignment for the ENEB454: Embedded Systems Course. It uses the Intel DE1-SoC Development board, and a VGA monitor to run a fully functional cannon ball game.

## Features
- Video driver: a driver to control the pixel buffer and char buffers in the DE1-SoC board. 
- HEX driver: a driver to control the HEX displays on the DE1-SoC board.
- KEY driver: a driver to control the KEY buttons on the DE1-SoC board.
- SW driver: a driver to control the SW switches on the DE1-SoC board.

## Usage
Download and place the following files in the same directory:
game.c
game.h
draw.h
address_map_arm.h
interrupt_ID.h

Download and compile the following files into drivers and place them in their own individual directories:
KEY_SW.c
LEDR_HEX.c
video.c

After compiling and installing all the drivers to run in the background, run the following command into the terminal to start the game:
gcc game.c -o game -lm
./game
