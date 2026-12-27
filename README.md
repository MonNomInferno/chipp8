# chipp8
Chip-8 Emulator written in C++ using SDL3 following OO.

The project implements the CHIP-8 virtual machine, including its memory, registers, stack, instruction execution, display, timers, and keypad. It also includes support for selected Super-CHIP (SCHIP) behaviours.

## Features

- CHIP-8 CPU emulation and opcode decoding.
- 4 KB of memory (RAM).
- 16 general-purpose 8-bit registers (V0–VF).
- 16-bit index register (I) and program counter (PC).
- Subroutine stack with push and pop operations.
- 64 × 32 monochrome display.
- Sprite rendering using XOR operations and collision detection.
- CHIP-8 hexadecimal keypad input.
- Delay and sound timers.
- Square-wave audio generation using SDL3.
- Pause, resume, and reset functionality.
- Configurable foreground and background colours.
- Optional retro pixelated display effect.
- Selected SCHIP compatibility behaviours.

## Technologies Used

- **C++** – Emulator implementation.
- **SDL3** – Graphics rendering, keyboard events, and audio.
- **Standard C++ Libraries (IOStream and FStream)** – File handling and basic operations.

## Controls

The CHIP-8 hexadecimal keypad is mapped to the following keyboard layout:

| CHIP-8 Keypad | Keyboard |
|:---:|:---:|
| 1 2 3 C | 1 2 3 4 |
| 4 5 6 D | Q W E R |
| 7 8 9 E | A S D F |
| A 0 B F | Z X C V |

### Emulator Controls

| Key | Action |
|---|---|
| SPACE | Pause / Resume |
| CAPS LOCK | Reset emulator |


## Testing

The emulator has been tested using following test ROMs:

- CHIP-8 Logo
- IBM Logo
- Opcode Test
- Flags
- Quirks
- Keypad


## Future Improvements

- Expand Super-CHIP instruction support.
- Command-line arguments.
- Add configurable emulation speed.
- Improve timing accuracy and instruction scheduling.
- Add support for different display resolutions and colour palettes.

## Useful Links
- https://tobiasvl.github.io/blog/write-a-chip-8-emulator/#instructions
- https://wiki.libsdl.org/SDL3/CategoryInit
- https://johnearnest.github.io/Octo/docs/chip8ref.pdf
- https://en.wikipedia.org/wiki/CHIP-8
- https://github.com/dmatlack/chip8/blob/master/roms/
- https://github.com/trapexit/chip-8_documentation
- https://archive.org/details/bitsavers_rcacosmacCManual1978_6956559/
- https://github.com/queso-fuego/chip8_emulator_c/blob/master/chip8.c
- https://github.com/Timendus/chip8-test-suite#quirks-test
- [https://www.youtube.com/watch?v=_h5lBdQVJLg](https://www.youtube.com/watch?v=YvZ3LGaNiS0&list=PLT7NbkyNWaqbyBMzdySdqjnfUFxt8rnU_&index=1)

## License

MIT-License

