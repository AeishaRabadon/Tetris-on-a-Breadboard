# Tetris-on-a-Breadboard
Playable Tetris on an ATmega328P with a custom ST7735R SPI display driver, no graphics library. Four synchronous state machines on a 5 ms timer-interrupt scheduler, buzzer music, and EEPROM high scores.

Source Files: 

tetris.cpp: main game firmware. Runs four synchronous state machines (button, game, display, buzzer) on a 5 ms timer-interrupt scheduler. Handles piece movement, rotation, line clearing, level-based speed-up, and EEPROM high scores.

timerISR.h, helper.h, spiAVR: UCR EE120B course-provided headers for timer setup, helpers, and SPI initialization.

Video:
[![Tetris demo](https://img.youtube.com/vi/YOUR_VIDEO_ID/maxresdefault.jpg)](https://youtu.be/lAsHmCCeCJY)

Documents:
