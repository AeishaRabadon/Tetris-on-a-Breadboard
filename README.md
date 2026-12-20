# Tetris on a Breadboard

A playable Tetris game on an ATmega328P (Elegoo Uno R3) with a custom ST7735R SPI display driver and no graphics library. Built for UC Riverside EE/CS 120B.

[![Tetris demo](https://img.youtube.com/vi/lAsHmCCeCJY/maxresdefault.jpg)](https://youtu.be/lAsHmCCeCJY)
*Click to watch the demo on YouTube*

## Features
- **Custom display driver:** ST7735R start-up sequence, rectangle fill, bitmap font, and block drawing over SPI. Only changed blocks are redrawn.
- **Four synchronous state machines** (button, game, display, buzzer) on a 5 ms timer-interrupt scheduler
- **Music that speeds up** with each level, plus pitch-changing sound effects for line clears, moves, landings, and game over
- **Top 5 high scores** saved in EEPROM, so they survive power loss
- **Extras:** fair 7-piece shuffle, landing outline, next-piece preview, hard drop, and wall kicks for rotation

## Controls
| Button | Pin | Action |
|---|---|---|
| Left | D2 | Slide piece (hold to repeat) |
| Right | D3 | Slide piece (hold to repeat) |
| Rotate | D4 | Rotate; nudges up to 2 squares sideways if blocked |
| Soft Drop | D5 | Hold to fall faster |
| Start/Pause | D6 | Start a game, or pause/resume |
| Hard Drop | A0 | Drop and lock instantly |
| Reset | A1 | End the game, return to title screen |

## Hardware
Elegoo Uno R3, HiLetGo 1.8" ST7735R display, passive buzzer, 7 buttons, 1k resistors, breadboard, jumper wires.

![Wiring diagram](Tetris%20Wiring.png)

## Design
![Task diagram](Task.png)

The full report has the pin table, state machine diagrams, and user guide: [Project report (PDF)](Aeisha%20Rabadon%20Tetris%20on%20a%20Breadboard.pdf)

## Source Files
- `tetris.cpp`: all of my code: display driver, game logic, music, sound effects, and EEPROM scores
- `timerISR.h`, `helper.h`, `spiAVR.h`: course-provided headers for the timer, helpers, and SPI setup

## Known Limitations
- Scores are saved only at game over, so pressing Reset mid-game discards the score
- Sound effects briefly interrupt the music because there is only one buzzer
- Scores display up to six digits
