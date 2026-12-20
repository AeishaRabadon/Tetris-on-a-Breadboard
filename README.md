# Tetris-on-a-Breadboard
Playable Tetris on an ATmega328P with a custom ST7735R SPI display driver, no graphics library. Four synchronous state machines on a 5 ms timer-interrupt scheduler, buzzer music, and EEPROM high scores.

Source Files: 

tetris.cpp: main game firmware. Runs four synchronous state machines (button, game, display, buzzer) on a 5 ms timer-interrupt scheduler. Handles piece movement, rotation, line clearing, level-based speed-up, and EEPROM high scores.

timerISR.h, helper.h, spiAVR: UCR EE120B course-provided headers for timer setup, helpers, and SPI initialization.

Click on Image to go on Youtube to watch a demonstration of how to play tetris on the breadboard:

[![Tetris demo](https://img.youtube.com/vi/lAsHmCCeCJY/maxresdefault.jpg)](https://youtu.be/lAsHmCCeCJY)

Document on the process and further description:

Aeisha Rabadon Tetris on a Breadboard.pdf
