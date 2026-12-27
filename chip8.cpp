#include <iostream>
#include <fstream>
#include <SDL3/SDL.h>

SDL_Window *window = nullptr;
SDL_Renderer *renderer = nullptr;

SDL_AudioStream *audio_stream = nullptr;
SDL_AudioDeviceID dev;

uint32_t square_wave_freq = 440;  // Frequency of square wave sound e.g. 440hz for middle A
uint32_t audio_sample_rate = 44100; 
int16_t volume = 3000;   


const uint8_t font[16*5] = {
        0xF0, 0x90, 0x90, 0x90, 0xF0,   // 0   
        0x20, 0x60, 0x20, 0x20, 0x70,   // 1  
        0xF0, 0x10, 0xF0, 0x80, 0xF0,   // 2 
        0xF0, 0x10, 0xF0, 0x10, 0xF0,   // 3
        0x90, 0x90, 0xF0, 0x10, 0x10,   // 4    
        0xF0, 0x80, 0xF0, 0x10, 0xF0,   // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0,   // 6
        0xF0, 0x10, 0x20, 0x40, 0x40,   // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0,   // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0,   // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90,   // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0,   // B
        0xF0, 0x80, 0x80, 0x80, 0xF0,   // C
        0xE0, 0x90, 0x90, 0x90, 0xE0,   // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0,   // E
        0xF0, 0x80, 0xF0, 0x80, 0x80,   // F
    };
    
class Stack
{
private:
    static const int MAX = 12;
    uint16_t arr[MAX];
    int top;
    uint16_t *stack_pointer = nullptr;

public:
    Stack()
    {
        top = -1;
    }
    void push(int x)
    {
        if (top == MAX - 1)
        {
            std::cout << "Stack Overflow\n";
            return;
        }
        arr[++top] = x;
        // stack_pointer = &arr[top];
    }
    uint16_t pop()
    {
        uint16_t popped = 0;
        if (top == -1)
        {
            std::cout << "Stack Underflow\n";
            return 0;
        }
        popped = arr[top];
        top--;
        // stack_pointer = &arr[top];
        return popped;
    }
    int peek()
    {
        if (top == -1)
        {
            std::cout << "Stack is Empty\n";
            return -1;
        }
        return arr[top];
    }
    bool isEmpty()
    {
        return top == -1;
    }
    bool isFull()
    {
        return top == MAX - 1;
    }
    // uint16_t * getStackPtr(){
    //     return stack_pointer;
    // }
    int size()
    {
        return top + 1;
    }
    void clear(){
        top = -1;
    }
};
class Chip8
{
public:
    bool schip_extension = false;          // SCHIP or chip8 quirks

    uint32_t bg_rgba = 0x000000FF; // colour to display
    uint32_t fg_rgba = 0xFFFFFFFF; // colour to display
    int scaleFactor = 10.0;
    bool retroLook = true;         // Pixelated look by drawing rectangles over drawn filled rectangles

    static const int window_width = 64;
    static const int window_height = 32;
    uint8_t ram[4096];     // main memory
    bool display[window_width * window_height]; // eassier way by creating a new array in memory
    Stack stack;           // subroutine stack (12 in original)
    uint8_t vRegisters[16];
    uint16_t iRegister = 0;
    uint16_t PC = 0;
    uint8_t delayTimer = 60; // decrements at 60hz when >0
    uint8_t soundTimer = 60; // decrements at 60hz and plays tone when >0
    bool keypad[16];    // for on and off
    bool waitingForKeyRelease = false;
    int pressedKey = -1;
    std::string rom_name;
    uint32_t entry_point = 0x200;
    bool draw = false;
    bool vblankAvailable = true;
    bool waitingForVBlank = false; // display waiting

    uint16_t opcode;
    uint16_t NNN;
    uint8_t NN;
    uint8_t N;
    uint8_t X;
    uint8_t Y;



    enum class State
    {
        RUNNING,
        QUIT,
        PAUSED,
    };
    State state;

    Chip8(std::string name)
    {
        // Setting 0 values to avoid unpredictable values
        memset(ram, 0, sizeof(ram));
        memset(display, 0, sizeof(display));    
        memset(vRegisters, 0, sizeof(vRegisters));

        // Loading Font
        memcpy(ram, font, sizeof(font));

        rom_name = name;
        state = State::RUNNING;
        PC = entry_point;
        loadRom();
    }

    void loadRom()
    {
        size_t MAX_SIZE = sizeof(ram) - entry_point;
        std::ifstream rom(rom_name, std::ios::binary);
        if (!rom)
        {
            std::cout << "ROM file " << rom_name << " does not exist" << std::endl;
            return;
        }
        rom.seekg(0, std::ios::end);
        size_t rom_size = rom.tellg();

        if (rom_size > MAX_SIZE)
        {
            std::cout << "ROM file " << rom_name << " exceeds the maximum size" << std::endl;
            return;
        }
        rom.seekg(0, std::ios::beg);

        rom.read(reinterpret_cast<char *>(&ram[entry_point]), rom_size); // error handling

        rom.close();
    }

    void emulate_instruction()
    {
        // Fetch opcode
        opcode = (ram[PC] << 8) | ram[PC + 1];

        PC += 2; // 2 bytes

        // Decode opcode
        NNN = opcode & 0x0FFF;
        NN = opcode & 0x00FF;
        N = opcode & 0x000F;
        X = (opcode >> 8) & 0x0F;
        Y = (opcode >> 4) & 0x0F;

        std::cout << opcode << " ";
        // Execute instruction
        switch (opcode & 0xF000)
        {
        case 0x0000:
            if (NN == 0xE0)
            {
                memset(display, 0, sizeof(display));
                std::cout << "Clear screen\n";
            }
            else if (NN == 0xEE)
            {
                // 0x00EE: Return from subroutine
                // Set program counter to last address on subroutine stack ("pop" it off the stack) so that next opcode will be fetched from that address.
                PC = stack.pop();
                std::cout << "Return from subroutine to address: " << PC << std::endl;
            }
            else
            {
                std::cout << "Unimplemented Opcode.\n";
            }
            break;

        case 0x1000:
            // 0x1NNN: Jump to address NNN
            PC = NNN;
            std::cout << "Jump to address NNN: " << NNN << std::endl;
            break;

        case 0x2000:
            // 0x2NNN: Call subroutine at NNN
            // Store current address to return to on subroutine stack ("push" it on the stack)
            //   and set program counter to subroutine address so that the next opcode
            //   is gotten from there.
            stack.push(PC);
            PC = NNN;
            std::cout << "Call subroutine at " << NNN << std::endl;
            break;

        case 0x3000:
            // 0x3XNN: Check if VX == NN, if so, skip the next instruction
            if(vRegisters[X] == NN) PC += 2;
            std::cout << "Check if V" << X << " " << vRegisters[X] << " == NN " << NN << ", skip next instruction if true: " << std::endl;
            break;

        case 0x4000:
            // 0x4XNN: Check if VX != NN, if so, skip the next instruction
            if(vRegisters[X] != NN) PC += 2;
            std::cout << "Check if V" << X << " " << vRegisters[X] << " != NN " << NN << ", skip next instruction if true: " << std::endl;
            break;

        case 0x5000:
            // 0x5XY0: Check if VX == VY, if so, skip the next instruction
            if(vRegisters[X] == vRegisters[Y]) PC += 2;
            std::cout << "Check if V" << X << " " << vRegisters[X] << " == V" << Y << " " << vRegisters[Y] << ", skip next instruction if true: " << std::endl;
            break;

        case 0x6000:
            // 6XNN: Set VX = NN
            vRegisters[X] = NN;
            std::cout << "Setting Vx = NN" << std::endl;
            break;

        case 0x7000:
            // 7XNN: Add NN to VX
            vRegisters[X] += NN;
            std::cout << "Setting NN = Vx" << std::endl;
            break;

        case 0x8000:
            switch (N)
            {
            case 0:
                // 0x8XY0: Set register VX = VY
                std::cout << "Set register V" << X << " " << (int)vRegisters[X] << " = V" << Y << " " << (int)vRegisters[Y] << ", Result: " << (int)vRegisters[Y] << std::endl;
                vRegisters[X] = vRegisters[Y];
                break;

            case 1:
                // 0x8XY1: Set register VX |= VY Bitwise OR
                std::cout << "Set register V" << X << " " << (int)vRegisters[X] << " |= V" << Y << " " << (int)vRegisters[Y] << ", Result: " << (int)(vRegisters[X] | vRegisters[Y]) << std::endl;
                vRegisters[X] |= vRegisters[Y];
                vRegisters[0xF] = 0;
                break;

            case 2:
                // 0x8XY2: Set register VX &= VY
                std::cout << "Set register V" << X << " " << (int)vRegisters[X] << " &= V" << Y << " " << (int)vRegisters[Y] << ", Result: " << (int)(vRegisters[X] & vRegisters[Y]) << std::endl;
                vRegisters[X] &= vRegisters[Y];
                vRegisters[0xF] = 0;
                break;

            case 3:
                // 0x8XY3: Set register VX ^= VY
                std::cout << "Set register V" << X << " " << (int)vRegisters[X] << " ^= V" << Y << " " << (int)vRegisters[Y] << ", Result: " << (int)(vRegisters[X] ^ vRegisters[Y]) << std::endl;
                vRegisters[X] ^= vRegisters[Y];
                vRegisters[0xF] = 0;
                break;

            case 4:
                // 0x8XY4: Set register VX += VY, set VF to 1 if carry
                std::cout << "Set register V" << X << " " << (int)vRegisters[X] << " += V" << Y << " " << (int)vRegisters[Y] << ", VF = 1 if carry; Result: " << (int)(vRegisters[X] + vRegisters[Y]) << ", VF = " << ((uint16_t)(vRegisters[X] + vRegisters[Y]) > 255) << std::endl;

                {
                    uint16_t sum = vRegisters[X] + vRegisters[Y];
                    vRegisters[X] = sum & 0xFF;
                    vRegisters[0xF] = (sum > 255);
                }
                break;

            case 5:
                // 0x8XY5: Set register VX -= VY, set VF to 1 if no borrow
                std::cout << "Set register V" << X << " " << (int)vRegisters[X] << " -= V" << Y << " " << (int)vRegisters[Y] << ", VF = 1 if no borrow; Result: " << (int)(vRegisters[X] - vRegisters[Y]) << ", VF = " << (vRegisters[X] >= vRegisters[Y]) << std::endl;
                {
                    uint8_t temp_register = vRegisters[X];
                    vRegisters[X] -= vRegisters[Y];
                    vRegisters[0xF] = (temp_register >= vRegisters[Y]);
                }
                break;

            case 6:
                // 0x   : Set register VX >>= 1, store shifted off bit in VF
                std::cout << "Set register V" << X << " " << (int)vRegisters[X] << " >>= 1, VF = shifted off bit (" << (vRegisters[X] & 1) << "); Result: " << (int)(vRegisters[X] >> 1) << std::endl;
                if(!schip_extension) vRegisters[X] = vRegisters[Y];
                {
                    uint8_t temp_register = vRegisters[X] & 1;
                    vRegisters[X] >>= 1;
                    vRegisters[0xF] = temp_register;
                }
                break;

            case 7:
                // 0x8XY7: Set register VX = VY - VX, set VF to 1 if no borrow
                std::cout << "Set register V" << X << " = V" << Y << " " << (int)vRegisters[Y] << " - V" << X << " " << (int)vRegisters[X] << ", VF = 1 if no borrow; Result: " << (int)(vRegisters[Y] - vRegisters[X]) << ", VF = " << (vRegisters[Y] >= vRegisters[X]) << std::endl;
                {
                    uint8_t vx = vRegisters[X]; // saving for 0xf case
                    uint8_t vy = vRegisters[Y];

                    vRegisters[X] = static_cast<uint8_t>(vy - vx);
                    vRegisters[0xF] = (vy >= vx) ? 1 : 0;
                }
                break;

            case 0xE:
                // 0x8XYE: Set register VX <<= 1, store shifted off bit in VF
                std::cout << "Set register V" << X << " " << (int)vRegisters[X] << " <<= 1, VF = shifted off bit (" << ((vRegisters[X] & 0x80) >> 7) << "); Result: " << (int)((vRegisters[X] << 1) & 0xFF) << std::endl;
                if(!schip_extension) vRegisters[X] = vRegisters[Y];
                {
                    uint8_t temp_register = (vRegisters[X] & 0x80) >> 7;
                    vRegisters[X] <<= 1;
                    vRegisters[0xF] = temp_register;
                }
                break;

            default:
                std::cout << "Wrong/Unimplemented Code" << std::endl;
                break;
            }
            break;

        case 0x9000:
            // 0x9XY0: Check if VX != VY; Skip next instruction if so
            std::cout << "Check if V " << X << " " << vRegisters[X] << " != " << Y << " " << vRegisters[Y] << ", skip next instruction if true\n";
            if(vRegisters[X] != vRegisters[Y]) PC += 2;
            break;

        case 0xA000:
            // 0xANNN: Set index register I to NNN
            std::cout << "Set I to NNN" << NNN << std::endl;
            iRegister = NNN;
            break;

        case 0xB000:
            // 0xBNNN: Jump to V0 + NNN
            std::cout << "Set PC to V0 " << vRegisters[0] << " + NNN " <<  NNN <<  "; Result: " << vRegisters[0] + NNN << std::endl;
            PC = vRegisters[0] + NNN;
            break;

        case 0xC000:
            // 0xCXNN: Sets register VX = rand() % 256 & NN (bitwise AND)
            std::cout << "Set V" << X << "  = rand() % 256 & NN " << NN << std::endl;
            vRegisters[X] = rand() % 256 & NN;
            break;

        case 0xD000: {
            // 0xDXYN: Draw N-height sprite at coords X,Y; Read from memory location I;
            // Screen pixels are XOR'd with sprite bits,
            // VF (Carry flag) is set if any screen pixels are set off;
            // Useful for collision detection or other reasons.
            
            std::cout << "Draw " << (int)N << " height sprite at coordinates (" << (int)vRegisters[X] << ", " << (int)vRegisters[Y] << ")" << ", memory location I = " << iRegister << ". Set VF = 1 if any pixels are turned off." << std::endl;
            
                if (!schip_extension && !vblankAvailable) {
                PC -= 2; // Execute this instruction again next frame
                waitingForVBlank = true;
                break;
            }

            vblankAvailable = false;

            uint8_t X_coord = vRegisters[X] % window_width;
            uint8_t Y_coord = vRegisters[Y] % window_height;
            const uint8_t orig_X = X_coord; // Original X value

            vRegisters[0xF] = 0;  // Initialize carry flag to 0

            // Loop over all N rows of the sprite
            for (uint8_t i = 0; i < N; i++) {
                // Get next byte/row of sprite data
                const uint8_t sprite_data = ram[iRegister + i];
                X_coord = orig_X;   // Reset X for next row to draw 

                for (int8_t j = 7; j >= 0; j--) {
                    // If sprite pixel/bit is on and display pixel is on, set carry flag
                    bool *pixel = &display[Y_coord * window_width + X_coord]; 
                    const bool sprite_bit = (sprite_data & (1 << j)); // to check sprite bit at position j

                    if (sprite_bit && *pixel) {
                        vRegisters[0xF] = 1;  
                    }

                    // XOR display pixel with sprite pixel/bit to set it on or off
                    *pixel ^= sprite_bit;
                    ++X_coord;

                    // Stop drawing this row if hit right edge of screen
                    if (X_coord >= window_width) break;
                }
                ++Y_coord;
                // Stop drawing entire sprite if hit bottom edge of screen
                if (Y_coord >= window_height) break;
            }
            draw = true; // Will update screen on next 60hz tick
            break;
        }

        case 0xE000:
            switch (NN)
            {
                case 0x9E:
                    // Skip if key is pressed
                    if (keypad[vRegisters[X] & 0x0F])
                        PC += 2;
                    break;

                case 0xA1:
                    // Skip if key is not pressed
                    if (!keypad[vRegisters[X] & 0x0F])
                        PC += 2;
                    break;

                default:
                    std::cout << "Unknown keypad opcode\n";
                    break;
            }
            break;

        case 0xF000:
            switch (NN)
            {
            case 0x0A:
            {
                if (!waitingForKeyRelease)
                {
                    bool found = false;

                    for (uint8_t i = 0; i < 16; i++)
                    {
                        if (keypad[i])
                        {
                            vRegisters[X] = i;
                            pressedKey = i;
                            waitingForKeyRelease = true;
                            found = true;
                            break;
                        }
                    }

                    // wait for key release, even after detecting a key
                    PC -= 2;
                }
                else
                {
                    // Keep waiting while the same key is held
                    if (keypad[pressedKey])
                    {
                        PC -= 2;
                    }
                    else
                    {
                        // Key released: allow execution to continue
                        waitingForKeyRelease = false;
                        pressedKey = -1;
                    }
                }

                break;
            }

            case 0x1E:
                // 0xFX1E: I += VX; Add VX to register I. For non-Amiga CHIP8, does not affect VF
                std::cout << "I " << iRegister << " += V" << X << " " << vRegisters[X] << " ; Result (I): 0x" <<iRegister + vRegisters[X] << std::endl;
                iRegister += vRegisters[X];
                break;

            case 0x07:
                // 0xFX07: VX = delay timer
                std::cout << "Set V" << X << " = delay timer value (0x" << delayTimer << std::endl;
                vRegisters[X] = delayTimer;
                break;

            case 0x15:
                // 0xFX15: delay timer = VX
                std::cout << "Set delay timer = " << vRegisters[X] << " in V" << X << std::endl;
                delayTimer = vRegisters[X];
                break;

            case 0x18:
                // 0xFX18: sound timer = VX
                std::cout << "Set sound timer = " << vRegisters[X] << " in V" << X << std::endl;
                soundTimer = vRegisters[X];
                break;

            case 0x29:
                // 0xFX29: Set register I to sprite location in memory for character in VX (0x0-0xF)
                std::cout << "Set I to sprite location in memory for character in V" << X << " (0x" << vRegisters[X] << "). Result(VX*5) = (0x" << vRegisters[X] * 5 << ")" << std::endl,
                iRegister = vRegisters[X] * 5;
                break;

            case 0x33:{
                // 0xFX33: Store Binary Coded Decimal representation of VX at memory offset from I;
                // I = hundred's place, I+1 = ten's place, I+2 = one's place
                std::cout << "Store BCD representation of V" << X << " (0x" << vRegisters[X] << ") at memory from I (0x" << iRegister << std::endl;
                uint8_t bcd_representation = vRegisters[X];
                ram[iRegister + 2] = bcd_representation % 10;
                ram[iRegister + 1] = (bcd_representation/10) % 10;
                ram[iRegister    ] = (bcd_representation/100) % 10;
                break;
            }

            case 0x55:
                // 0xFX55: Register dump V0-VX inclusive to memory offset from I;
                // SCHIP does not inrement I, CHIP8 does increment I
                std::cout << "Register dump V0-V" << X << " (0x" << vRegisters[X] << ") inclusive at memory from I (0x" << iRegister << ")" << std::endl;
                for (uint8_t i = 0; i <= X; i++){
                    if(schip_extension) ram[iRegister+i] = vRegisters[i];
                    else ram[iRegister ++] = vRegisters[i];
                }
                break;

            case 0x65:
                // 0xFX65: Register load V0-VX inclusive from memory offset from I;
                // SCHIP does not inrement I, CHIP8 does increment I
                 std::cout << "Register load V0-V" << X << " (0x" << vRegisters[X] << ") inclusive at memory from I (0x" << iRegister << ")" << std::endl;
                for (uint8_t i = 0; i <= X; i++){
                    if(schip_extension) vRegisters[i] = ram[iRegister+i];
                    else vRegisters[i] = ram[iRegister ++];
                }
                break;

            default:
                break;
            }
            break;

        default:
            std::cout << "Unimplemented Opcode.\n";
            break; // Unimplemented or invalid opcode
        }
    }

    void reset()
{
    // Clear memory
    memset(ram, 0, sizeof(ram));

    // Reload font into memory
    memcpy(ram, font, sizeof(font));

    // Clear display and registers
    memset(display, 0, sizeof(display));
    memset(vRegisters, 0, sizeof(vRegisters));
    memset(keypad, 0, sizeof(keypad));

    // Reset stack
    stack.clear();

    // Reset registers
    iRegister = 0;
    PC = entry_point;

    // Reset timers
    delayTimer = 0;
    soundTimer = 0;

    // Reset opcode-related variables
    opcode = 0;
    NNN = 0;
    NN = 0;
    N = 0;
    X = 0;
    Y = 0;

    // Reload ROM
    loadRom();

    // Start emulator again
    state = State::RUNNING;

    std::cout << "CHIP-8 Reset!" << std::endl;
}

} chip8("5-quirks.ch8"); // ROM NAME

// SDL Audio callback
// Fill out stream/audio buffer with data
void audio_callback(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount){
    int16_t *audio_data = new int16_t[additional_amount / sizeof(int16_t)];

    static uint32_t running_sample_index = 0;

    const int32_t square_wave_period = audio_sample_rate / square_wave_freq;
    const int32_t half_square_wave_period = square_wave_period / 2;         // equal ups and downs

    int sample_count = additional_amount / sizeof(int16_t);

    for (int i = 0; i < sample_count; i++) {
        audio_data[i] = ((running_sample_index++ / half_square_wave_period) % 2) ? volume : -volume;
    }

    SDL_PutAudioStreamData(stream, audio_data, sample_count * sizeof(int16_t));

    delete[] audio_data;
}


bool sdl_init()
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO))
    {
        std::cerr << "SDL_Init Error: " << SDL_GetError() << '\n';
        return false;
    }

    window = SDL_CreateWindow(
        "SDL3 Window",
        chip8.window_width * chip8.scaleFactor,
        chip8.window_height * chip8.scaleFactor,
        0);

    if (!window)
    {
        std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << '\n';
        SDL_Quit();
        return false;
    }

    chip8.state = Chip8::State::RUNNING;


    // Audio setup
    SDL_AudioSpec spec{};

    spec.format = SDL_AUDIO_S16;
    spec.channels = 1;
    spec.freq = audio_sample_rate;

    audio_stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
        &spec,
        audio_callback,
        nullptr
    );

    if (!audio_stream) {
        SDL_Log("Audio error: %s", SDL_GetError());
        return false;
    }
    return true;
}

void sdl_finish()
{
    SDL_DestroyAudioStream(audio_stream);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    chip8.state = Chip8::State::QUIT;
    SDL_Quit();
}

void update_screen(Chip8 &chip8, SDL_Renderer *renderer){

    SDL_FRect rect = {.x = 0.0f, .y = 0.0f, .w = static_cast<float>(chip8.scaleFactor), .h = static_cast<float>(chip8.scaleFactor)};

    // Grab bg color values to draw outlines
    const uint8_t bg_r = (chip8.bg_rgba >> 24) & 0xFF;
    const uint8_t bg_g = (chip8.bg_rgba >> 16) & 0xFF;
    const uint8_t bg_b = (chip8.bg_rgba >>  8) & 0xFF;
    const uint8_t bg_a = (chip8.bg_rgba >>  0) & 0xFF;

    // Grab fg color values to draw 
    const uint8_t fg_r = (chip8.fg_rgba >> 24) & 0xFF;
    const uint8_t fg_g = (chip8.fg_rgba >> 16) & 0xFF;
    const uint8_t fg_b = (chip8.fg_rgba >>  8) & 0xFF;
    const uint8_t fg_a = (chip8.fg_rgba >>  0) & 0xFF;


    // Loop through display pixels, draw a rectangle per pixel to the SDL window
    for (uint32_t i = 0; i < sizeof(chip8.display); i++) {
        // Translate 1D index i value to 2D X/Y coordinates
        // X = i % window width
        // Y = i / window width
        rect.x = (i % chip8.window_width) * chip8.scaleFactor;
        rect.y = (i / chip8.window_width) * chip8.scaleFactor;

        if (chip8.display[i]) {
            // Pixel is on, draw foreground color
            SDL_SetRenderDrawColor(renderer, fg_r, fg_g, fg_b, fg_a);
            SDL_RenderFillRect(renderer, &rect);

            if(chip8.retroLook){
                SDL_SetRenderDrawColor(renderer, bg_r, bg_g, bg_b, bg_a);
                SDL_RenderRect(renderer, &rect);
            }
        } 
        else {
            // Pixel is off, draw background color
            SDL_SetRenderDrawColor(renderer, bg_r, bg_g, bg_b, bg_a);
            SDL_RenderFillRect(renderer, &rect);
        }
    }
    SDL_RenderPresent(renderer);
}

void update_timer(Chip8 &chip8) {
    if (chip8.delayTimer > 0) 
        chip8.delayTimer--;

    if (chip8.soundTimer > 0) {
        chip8.soundTimer--;
        SDL_ResumeAudioStreamDevice(audio_stream); // Play sound
    } else {
        SDL_PauseAudioStreamDevice(audio_stream);
        // Pause sound
    }
}

void clear_screen(Chip8 &chip8)
{
    uint8_t r = (chip8.bg_rgba >> 24) & 0xFF;
    uint8_t g = (chip8.bg_rgba >> 16) & 0xFF;
    uint8_t b = (chip8.bg_rgba >> 8) & 0xFF;
    uint8_t a = (chip8.bg_rgba >> 0) & 0xFF;
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
    SDL_RenderClear(renderer);
}

int main()
{
    // Initializing window
    if (!sdl_init())
        return 1;

    // Creating a renderer
    renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer)
    {
        std::cerr << "Could not create renderer" << SDL_GetError();
        return 1;
    }

    // Initial screen

    SDL_Event event;


    // Polling
    while (chip8.state != Chip8::State::QUIT)
    {
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                chip8.state = Chip8::State::QUIT;
            }

            if (event.type == SDL_EVENT_KEY_DOWN)
            {
                if (event.key.key == SDLK_SPACE)
                {
                    if (chip8.state == Chip8::State::RUNNING){
                        chip8.state = Chip8::State::PAUSED;
                        std::cout << "Paused" << std::endl;
                    }
                    else if (chip8.state == Chip8::State::PAUSED){
                        chip8.state = Chip8::State::RUNNING;
                        std::cout << "Running Again" << std::endl;
                    }
                }

                if(event.key.key == SDLK_CAPSLOCK) chip8.reset();

                if(event.key.key == SDLK_3) chip8.keypad[0x3] = true;
                if(event.key.key == SDLK_1) chip8.keypad[0x1] = true;
                if(event.key.key == SDLK_2) chip8.keypad[0x2] = true;
                if(event.key.key == SDLK_4) chip8.keypad[0xC] = true;

                if(event.key.key == SDLK_Q) chip8.keypad[0x4] = true;
                if(event.key.key == SDLK_W) chip8.keypad[0x5] = true;
                if(event.key.key == SDLK_E) chip8.keypad[0x6] = true;
                if(event.key.key == SDLK_R) chip8.keypad[0xD] = true;

                if(event.key.key == SDLK_A) chip8.keypad[0x7] = true;
                if(event.key.key == SDLK_S) chip8.keypad[0x8] = true;
                if(event.key.key == SDLK_D) chip8.keypad[0x9] = true;
                if(event.key.key == SDLK_F) chip8.keypad[0xE] = true;

                if(event.key.key == SDLK_Z) chip8.keypad[0xA] = true;
                if(event.key.key == SDLK_X) chip8.keypad[0x0] = true;
                if(event.key.key == SDLK_C) chip8.keypad[0xB] = true;
                if(event.key.key == SDLK_V) chip8.keypad[0xF] = true;
            }
            if (event.type == SDL_EVENT_KEY_UP){
                if(event.key.key == SDLK_1) chip8.keypad[0x1] = false;
                if(event.key.key == SDLK_3) chip8.keypad[0x3] = false;
                if(event.key.key == SDLK_2) chip8.keypad[0x2] = false;
                if(event.key.key == SDLK_4) chip8.keypad[0xC] = false;

                if(event.key.key == SDLK_Q) chip8.keypad[0x4] = false;
                if(event.key.key == SDLK_W) chip8.keypad[0x5] = false;
                if(event.key.key == SDLK_E) chip8.keypad[0x6] = false;
                if(event.key.key == SDLK_R) chip8.keypad[0xD] = false;

                if(event.key.key == SDLK_A) chip8.keypad[0x7] = false;
                if(event.key.key == SDLK_S) chip8.keypad[0x8] = false;
                if(event.key.key == SDLK_D) chip8.keypad[0x9] = false;
                if(event.key.key == SDLK_F) chip8.keypad[0xE] = false;

                if(event.key.key == SDLK_Z) chip8.keypad[0xA] = false;
                if(event.key.key == SDLK_X) chip8.keypad[0x0] = false;
                if(event.key.key == SDLK_C) chip8.keypad[0xB] = false;
                if(event.key.key == SDLK_V) chip8.keypad[0xF] = false;
            }
        }

        const uint64_t start_frame_time = SDL_GetPerformanceCounter();


        if (chip8.state == Chip8::State::RUNNING) {

            // New frame = new vertical blank opportunity
            chip8.vblankAvailable = true;
            chip8.waitingForVBlank = false;

            for (int i = 0; i < 10; i++) {

                chip8.emulate_instruction();

                // Stop executing instructions if DXYN is waiting
                if (chip8.waitingForVBlank)
                    break;
            }

            update_timer(chip8);
        }

        const uint64_t end_frame_time = SDL_GetPerformanceCounter();

        const double time_elapsed = (end_frame_time - start_frame_time) * 1000.0 / SDL_GetPerformanceFrequency();



        clear_screen(chip8);
        if(chip8.draw) {
            update_screen(chip8, renderer);
            chip8.draw = false;
        }


        if (time_elapsed < 16.67) {
            SDL_Delay((uint32_t)(16.67 - time_elapsed));
        }
    }

    // Cleaning Up
            // SDL_Delay(5000);            // let device play for 5 seconds

    sdl_finish();
    return 0;
}