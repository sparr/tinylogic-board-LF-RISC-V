/* OpenDUNE's video driver for the guide's CPU with one Big Memory (../PLAN.md), in place of
   video_dos.c: the game draws its screen 0 straight into the 320x200 pixel screen, whose palette is
   the game's, the mouse is the screen's touch, and keys come from the keyboard of key parts as AT
   scancodes. Built with -DDOS, so the timer is polled from the clock. */
#include <stdio.h>
#include "types.h"
#include "video.h"
#include "../gfx.h"
#include "../input/input.h"
#include "../input/mouse.h"
#include "../os/error.h"

#include "tl.h"
#include "keys.h"

/* Frames: the emulator's frame marker (-F tl_frame), once each Video_Tick */
__attribute__((noinline)) void tl_frame(void) { __asm__ volatile(""); }


static uint16 s_mouseX = SCREEN_WIDTH / 2, s_mouseY = SCREEN_HEIGHT / 2;
static uint16 s_minX = 0, s_maxX = SCREEN_WIDTH - 1, s_minY = 0, s_maxY = SCREEN_HEIGHT - 1;
static bool s_left, s_right;

/* the controls, on the text screen at start-up */
__attribute__((constructor)) static void tl_usage(void) {
    printf("DUNE II\n"
           "Touch: click (select, order, build)\n"
           "Ctrl + touch: right click\n"
           "Delete: Esc\n"
           "Keys work as on the PC\n");
}

bool Video_Init(int screen_magnification, VideoScaleFilter filter)
{
	(void)screen_magnification;
	(void)filter;
	return true;
}

void Video_Uninit(void) {}

/* AT scancodes (set 1) for keymap.h's keys; 0 for none. Arrows and the keys above them are sent
   as the keypad's, as OpenDUNE's SDL drivers do. */
static uint8 scancode(int key)
{
	static const uint8 letters[26] = {
		0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
		0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C
	};
	static const uint8 digits[10] = { 0x0B, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A };
	static const struct { int key; uint8 code; } others[] = {
		{KEY_SPACE, 0x39}, {KEY_ENTER, 0x1C}, {KEY_KPENTER, 0x1C}, {KEY_BKSPC, 0x0E}, {KEY_TAB, 0x0F},
		{KEY_ESC, 0x01}, {KEY_MINUS, 0x0C}, {KEY_EQUALS, 0x0D}, {KEY_LBRACKET, 0x1A},
		{KEY_RBRACKET, 0x1B}, {KEY_SEMICOLON, 0x27}, {KEY_QUOTE, 0x28}, {KEY_BACKQUOTE, 0x29},
		{KEY_BACKSLASH, 0x2B}, {KEY_COMMA, 0x33}, {KEY_PERIOD, 0x34}, {KEY_SLASH, 0x35},
		{KEY_LSHIFT, 0x2A}, {KEY_RSHIFT, 0x36}, {KEY_LCTRL, 0x1D}, {KEY_LALT, 0x38},
		{KEY_F1, 0x3B}, {KEY_F2, 0x3C}, {KEY_F3, 0x3D}, {KEY_F4, 0x3E}, {KEY_F5, 0x3F},
		{KEY_F6, 0x40}, {KEY_F7, 0x41}, {KEY_F8, 0x42}, {KEY_F9, 0x43}, {KEY_F10, 0x44},
		{KEY_F11, 0x57}, {KEY_F12, 0x58},
		{KEY_UP, 0x48}, {KEY_DOWN, 0x50}, {KEY_LEFT, 0x4B}, {KEY_RIGHT, 0x4D},
		{KEY_PGUP, 0x49}, {KEY_PGDN, 0x51}, {KEY_END, 0x4F}, {KEY_INS, 0x52}, {KEY_DEL, 0x01},
	};
	if (key >= KEY_A && key < KEY_A + 26) return letters[key - KEY_A];
	if (key >= KEY_0 && key < KEY_0 + 10) return digits[key - KEY_0];
	for (unsigned i = 0; i < sizeof others / sizeof *others; i++)
		if (others[i].key == key) return others[i].code;
	return 0;
}

/* The keys a game might read, polled each tick */
static const int s_polled[] = {
	KEY_SPACE, KEY_ENTER, KEY_KPENTER, KEY_BKSPC, KEY_TAB, KEY_ESC, KEY_MINUS, KEY_EQUALS,
	KEY_LBRACKET, KEY_RBRACKET, KEY_SEMICOLON, KEY_QUOTE, KEY_BACKQUOTE, KEY_BACKSLASH, KEY_COMMA,
	KEY_PERIOD, KEY_SLASH, KEY_LSHIFT, KEY_RSHIFT, KEY_LCTRL, KEY_LALT, KEY_F1, KEY_F2, KEY_F3,
	KEY_F4, KEY_F5, KEY_F6, KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_F11, KEY_F12, KEY_UP, KEY_DOWN,
	KEY_LEFT, KEY_RIGHT, KEY_PGUP, KEY_PGDN, KEY_END, KEY_INS, KEY_DEL,
};

static void key_changes(int key)
{
	uint8 code;
	if (tl_key_pressed(key)) {
		code = scancode(key);
		if (code) Input_EventHandler(code);
	} else if (tl_key_released(key)) {
		code = scancode(key);
		if (code) Input_EventHandler(code | 0x80);
	}
}

/* Touch is the left button, or the right one while Ctrl (either) is held when it starts. While
   untouched, the pointer stays where the last touch left it. */
void Video_Tick(void)
{
	uint32 t = TL_TOUCH;
	bool down = (t >> 31) != 0;
	bool left = s_left, right = s_right;
	tl_keys_poll();
	for (int k = KEY_A; k < KEY_A + 26; k++) key_changes(k);
	for (int k = KEY_0; k < KEY_0 + 10; k++) key_changes(k);
	for (unsigned i = 0; i < sizeof s_polled / sizeof *s_polled; i++) key_changes(s_polled[i]);

	if (down) {
		uint16 x = t & 0xFFFF, y = (t >> 16) & 0xFF;
		s_mouseX = x < s_minX ? s_minX : x > s_maxX ? s_maxX : x;
		s_mouseY = y < s_minY ? s_minY : y > s_maxY ? s_maxY : y;
		if (!s_left && !s_right) {
			if (tl_key_held(KEY_CTRL)) right = true; else left = true;
		}
	} else {
		left = right = false;
	}
	/* as the other drivers, only on a change */
	static uint16 lastX = 0xFFFF, lastY;
	if (left != s_left || right != s_right || s_mouseX != lastX || s_mouseY != lastY) {
		s_left = left;
		s_right = right;
		lastX = s_mouseX;
		lastY = s_mouseY;
		Mouse_EventHandler(s_mouseX, s_mouseY, s_left, s_right);
	}

	GFX_Screen_SetClean(SCREEN_0);
	tl_frame();
}

/* VGA palette values are 6 bits */
void Video_SetPalette(void *palette, int from, int length)
{
	const uint8 *p = palette;
	for (int i = from; i < from + length; i++, p += 3)
		tl_set_colour(i, (uint32)(p[0] << 2 | p[0] >> 4) << 16 | (p[1] << 2 | p[1] >> 4) << 8 | (p[2] << 2 | p[2] >> 4));
}

void Video_Mouse_SetPosition(uint16 x, uint16 y)
{
	s_mouseX = x;
	s_mouseY = y;
}

void Video_Mouse_SetRegion(uint16 minX, uint16 maxX, uint16 minY, uint16 maxY)
{
	s_minX = minX;
	s_maxX = maxX;
	s_minY = minY;
	s_maxY = maxY;
}

/* The screen shake of a big explosion: not shown */
void Video_SetOffset(uint16 offset) { (void)offset; }

void *Video_GetFrameBuffer(uint16 size)
{
	(void)size;
	return TL_SCREEN;
}
