/* The keyboard of key parts for the ports: key states, newly pressed keys, and characters.
   Key numbers are ../../elite/platform/keymap.h's (KEY_A, KEY_ENTER, ...). */
#pragma once
#include <stdint.h>
#include "../../elite/platform/keymap.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Read the keyboard: afterwards tl_key_held and tl_key_pressed describe this reading. */
void tl_keys_poll(void);
/* held now */
int tl_key_held(int key);
/* held now and not at the reading before */
int tl_key_pressed(int key);
/* released since the reading before */
int tl_key_released(int key);
/* The key's character, with Shift or Caps Lock as given, or 0 if it has none. Enter is '\n',
   Backspace '\b', Tab '\t'. */
int tl_key_char(int key, int shift);
/* The next newly pressed key since the last call (polling when none is waiting), as
   TL_CHAR(c) for a character or the key number plus TL_KEYCODE for any other key; -1 if none. */
#define TL_KEYCODE 0x10000
int tl_getkey(void);
#ifdef __cplusplus
}
#endif
