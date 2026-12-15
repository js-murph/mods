#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/glcorearb.h>

// Compose only opaque rectangles, in 1280 x 720 game coordinates. A blit at
// presentation time doesn't need the game's shaders, VAO or blend settings.
enum { ink = 0x272435, paper = 0xfff5dc, gold = 0xffca57, green = 0x12645b,
       muted = 0x685f69, white = 0xffffff, stripe = 0xf5e8ce };
static unsigned pixels[720][1280];
static int screen_w, screen_h, view_w, view_h;
static int mouse_x, mouse_y;
extern const unsigned char glyphs[];

static void rect(int x, int y, int w, int h, unsigned color) {
    for (int i = y; i < y+h; ++i)
        for (int j = x; j < x+w; ++j) pixels[i][j] = color | 0xff000000;
}

static int width(const char *s) {
    int n = 0;
    while (*s) n += glyphs[(unsigned char)*s++];
    return n;
}

static void text(int x, int y, const char *s, unsigned color) {
    while (*s) {
        unsigned c = (unsigned char)*s++;
        const unsigned char *mask = glyphs + 256 + c*28*28;
        if (x+28 > 1280) break;
        for (int i = 0; i < 28; ++i) {
            for (int j = 0; j < 28; ++j) {
                unsigned a = *mask++;
                if (!a) continue;
                unsigned bg = pixels[y+i][x+j], b = 255-a;
                unsigned rb = ((color & 0xff00ff)*a + (bg & 0xff00ff)*b) >> 8;
                unsigned g = ((color & 0xff00)*a + (bg & 0xff00)*b) >> 8;
                pixels[y+i][x+j] = 0xff000000 | (rb & 0xff00ff) | (g & 0xff00);
            }
        }
        x += glyphs[c];
    }
}

static void center(int x, int y, const char *s, unsigned color) {
    text(x-width(s)/2, y, s, color);
}

static void number(int x, int y, int n, unsigned color) {
    char buf[12], *s = buf + 11;
    *s = 0;
    unsigned value = n < 0 ? -(unsigned)n : (unsigned)n;
    do {
        *--s = '0' + value%10;
        value /= 10;
    } while (value);
    if (n < 0) *--s = '-';
    center(x, y, s, color);
}

#define FUNCTIONS(X) X(GetIntegerv) X(GenTextures) X(BindTexture) X(TexImage2D) \
    X(TexSubImage2D) X(GenFramebuffers) X(BindFramebuffer) X(FramebufferTexture2D) \
    X(BlitFramebuffer) X(PixelStorei) X(IsEnabled) X(Disable) X(Enable)
#define DECLARE(name) static __typeof__(gl##name) *name;
FUNCTIONS(DECLARE)
static unsigned texture, framebuffer;
static int prev_texture, prev_read, prev_draw, prev_stride, scissor;

static bool begin(void) {
    SDL_Window *window = SDL_GL_GetCurrentWindow();
    if (!window || !SDL_GetWindowSizeInPixels(window, &screen_w, &screen_h) ||
        screen_w <= 0 || screen_h <= 0) return false;
    view_w = screen_w < screen_h*16/9 ? screen_w : screen_h*16/9;
    view_h = view_w*9/16;
    if (!framebuffer) {
#define LOAD(name) name = (__typeof__(name))SDL_GL_GetProcAddress("gl" #name); if (!name) return false;
        FUNCTIONS(LOAD)
    }
    GetIntegerv(GL_TEXTURE_BINDING_2D, &prev_texture);
    GetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prev_read);
    GetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &prev_draw);
    GetIntegerv(GL_UNPACK_ROW_LENGTH, &prev_stride);
    scissor = IsEnabled(GL_SCISSOR_TEST);
    if (scissor) Disable(GL_SCISSOR_TEST);
    PixelStorei(GL_UNPACK_ROW_LENGTH, 1280);
    BindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    if (!framebuffer) {
        GenTextures(1, &texture);
        BindTexture(GL_TEXTURE_2D, texture);
        TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1280, 720, 0, GL_BGRA, GL_UNSIGNED_BYTE, NULL);
        GenFramebuffers(1, &framebuffer);
        BindFramebuffer(GL_READ_FRAMEBUFFER, framebuffer);
        FramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    } else {
        BindTexture(GL_TEXTURE_2D, texture);
        BindFramebuffer(GL_READ_FRAMEBUFFER, framebuffer);
    }
    return true;
}

static void show(int x, int y, int w, int h) {
    int left = (screen_w-view_w)/2, top = (screen_h+view_h)/2;
    TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, &pixels[y][x]);
    BlitFramebuffer(0, 0, w, h, left+x*view_w/1280, top-y*view_h/720,
                    left+(x+w)*view_w/1280, top-(y+h)*view_h/720, GL_COLOR_BUFFER_BIT, GL_LINEAR);
}

static void end(void) {
    BindFramebuffer(GL_READ_FRAMEBUFFER, prev_read);
    BindFramebuffer(GL_DRAW_FRAMEBUFFER, prev_draw);
    BindTexture(GL_TEXTURE_2D, prev_texture);
    PixelStorei(GL_UNPACK_ROW_LENGTH, prev_stride);
    if (scissor) Enable(GL_SCISSOR_TEST);
}
