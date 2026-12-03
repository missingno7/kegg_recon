/* Handle player input during gameplay. */
#include "hw.h"
#include "game.h"
extern unsigned char keyboard_scan_byte;
extern unsigned char current_ascii;
extern unsigned char level_number;
extern int remaining_brick_count;
void spawn_falling_spell(unsigned char spell_id, unsigned char variant, int x, int y);
extern int spell_count;
extern struct PlayerInputFlags *player_key_flags;
void update_racket_movement_bounds(void);

#define ASCII_KEY_PERIOD 0x2e
#define ASCII_KEY_STAR 0x2a
#define ASCII_KEY_SLASH 0x2f
#define ASCII_KEY_G 0x47
#define ASCII_KEY_7 0x37
#define ASCII_KEY_9 0x39
#define ASCII_UPPERCASE_A 0x41
#define ASCII_UPPERCASE_Z 0x5a
#define KEYBOARD_SCAN_CODE_S 0x1b
#define PLAYER_CONTROL_FLAG_CLEAR_40 0xbf
#define LAST_LEVEL_DIGIT 9
#define ENDING_LEVEL_NUMBER 0x3c

void handle_gameplay_keypress(void)
{
    if (current_ascii == ASCII_KEY_PERIOD && (keyboard_scan_byte & KEYBOARD_RELEASE_BIT) == 0)
        current_ascii = 0;

    if (current_ascii == ASCII_KEY_STAR && (keyboard_scan_byte & KEYBOARD_RELEASE_BIT) == 0) {
        level_number = (level_number / 10) * 10 + LAST_LEVEL_DIGIT;
        remaining_brick_count = 0;
        spell_count = 0;
        current_ascii = 0;
    }
    if (current_ascii == ASCII_KEY_SLASH && (keyboard_scan_byte & KEYBOARD_RELEASE_BIT) == 0) {
        remaining_brick_count = 0;
        spell_count = 0;
        current_ascii = 0;
    }
    if (current_ascii >= ASCII_UPPERCASE_A && current_ascii <= ASCII_UPPERCASE_Z && (keyboard_scan_byte & KEYBOARD_RELEASE_BIT) == 0) {
        spawn_falling_spell(current_ascii - ASCII_UPPERCASE_A, 0, 0xa0, 0x64);
        current_ascii = 0;
    }
    if (current_ascii == ASCII_KEY_SLASH && (keyboard_scan_byte & KEYBOARD_RELEASE_BIT) == 0) {
        spawn_falling_spell(0x1a, 0, 0xa0, 0x64);
        current_ascii = 0;
    }
    if (current_ascii == ASCII_KEY_7 && (keyboard_scan_byte & KEYBOARD_RELEASE_BIT) == 0) {
        spawn_falling_spell(6, 0, 0xa0, 0x64);
        current_ascii = 0;
    }
    if (current_ascii == ASCII_KEY_9 && (keyboard_scan_byte & KEYBOARD_RELEASE_BIT) == 0) {
        spawn_falling_spell(0xf, 0, 0xa0, 0x64);
        current_ascii = 0;
    }
    if (current_ascii == ASCII_KEY_PERIOD && (keyboard_scan_byte & KEYBOARD_RELEASE_BIT) == 0) {
        player_key_flags->spell_flags &= PLAYER_SPELL_FLAG_CLEAR_SHRINK;
        update_racket_movement_bounds();
        player_key_flags->control_flags &= PLAYER_CONTROL_FLAG_CLEAR_40;
        player_key_flags->control_flags &= PLAYER_CONTROL_FLAG_CLEAR_SPELL_ANIMATION;
        current_ascii = 0;
    }
    if (current_ascii == ASCII_KEY_G) {
        current_ascii = 0;
        remaining_brick_count = 0;
    }
    if (keyboard_scan_byte == KEYBOARD_SCAN_CODE_S) {
        level_number = ENDING_LEVEL_NUMBER;
        remaining_brick_count = 0;
    }
}
