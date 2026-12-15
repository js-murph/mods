/* Steam 25143593: game component updates, SDL3 exports and GDI import. */
house_tick = 0x1fe940;
is_kitten = 0xd3130;
chooser_tick = 0x13fa20;
session = 0x13dac30;
generation = 0x13dac38;
SDL_PollEvent = 0xba7790;
SDL_GL_GetProcAddress = 0xba54e0;
SDL_GL_GetCurrentWindow = 0xba54d0;
SDL_GetWindowSize = 0xba6c90;
SDL_GetWindowSizeInPixels = 0xba6ca0;
SDL_GetMouseState = 0xba62d0;
SDL_TextInputActive = 0xba89a0;
swap_buffers = 0xe3f060;
SECTIONS {
    .text : { *(.text*) *(.rodata*) }
    .bss ALIGN(4096) (NOLOAD) : {
        state_start = .;
        *(.bss*)
        . = ALIGN(4096);
        state_end = .;
    }
    /DISCARD/ : { *(.note*) *(.eh_frame*) *(.comment*) }
}
