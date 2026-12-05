/*
 *  input/keyboard.hxx
 *
 *  keyboard input device
 */

#include <core/core.hxx>

#include "raw_input.hxx"

#include "sokol_app.h"

#ifndef simulator_input_keyboard_hxx
#define simulator_input_keyboard_hxx

namespace input {
using namespace core;

#define KEY_DEFS(X)                                                                                \
    X(key_a, SAPP_KEYCODE_A, 'a', 'A')                                                             \
    X(key_b, SAPP_KEYCODE_B, 'b', 'B')                                                             \
    X(key_c, SAPP_KEYCODE_C, 'c', 'C')                                                             \
    X(key_d, SAPP_KEYCODE_D, 'd', 'D')                                                             \
    X(key_e, SAPP_KEYCODE_E, 'e', 'E')                                                             \
    X(key_f, SAPP_KEYCODE_F, 'f', 'F')                                                             \
    X(key_g, SAPP_KEYCODE_G, 'g', 'G')                                                             \
    X(key_h, SAPP_KEYCODE_H, 'h', 'H')                                                             \
    X(key_i, SAPP_KEYCODE_I, 'i', 'I')                                                             \
    X(key_j, SAPP_KEYCODE_J, 'j', 'J')                                                             \
    X(key_k, SAPP_KEYCODE_K, 'k', 'K')                                                             \
    X(key_l, SAPP_KEYCODE_L, 'l', 'L')                                                             \
    X(key_m, SAPP_KEYCODE_M, 'm', 'M')                                                             \
    X(key_n, SAPP_KEYCODE_N, 'n', 'N')                                                             \
    X(key_o, SAPP_KEYCODE_O, 'o', 'O')                                                             \
    X(key_p, SAPP_KEYCODE_P, 'p', 'P')                                                             \
    X(key_q, SAPP_KEYCODE_Q, 'q', 'Q')                                                             \
    X(key_r, SAPP_KEYCODE_R, 'r', 'R')                                                             \
    X(key_s, SAPP_KEYCODE_S, 's', 'S')                                                             \
    X(key_t, SAPP_KEYCODE_T, 't', 'T')                                                             \
    X(key_u, SAPP_KEYCODE_U, 'u', 'U')                                                             \
    X(key_v, SAPP_KEYCODE_V, 'v', 'V')                                                             \
    X(key_w, SAPP_KEYCODE_W, 'w', 'W')                                                             \
    X(key_x, SAPP_KEYCODE_X, 'x', 'X')                                                             \
    X(key_y, SAPP_KEYCODE_Y, 'y', 'Y')                                                             \
    X(key_z, SAPP_KEYCODE_Z, 'z', 'Z')                                                             \
    X(key_zero, SAPP_KEYCODE_0, '0', ')')                                                          \
    X(key_one, SAPP_KEYCODE_1, '1', '!')                                                           \
    X(key_two, SAPP_KEYCODE_2, '2', '@')                                                           \
    X(key_three, SAPP_KEYCODE_3, '3', '#')                                                         \
    X(key_four, SAPP_KEYCODE_4, '4', '$')                                                          \
    X(key_five, SAPP_KEYCODE_5, '5', '%')                                                          \
    X(key_six, SAPP_KEYCODE_6, '6', '^')                                                           \
    X(key_seven, SAPP_KEYCODE_7, '7', '&')                                                         \
    X(key_eight, SAPP_KEYCODE_8, '8', '*')                                                         \
    X(key_nine, SAPP_KEYCODE_9, '9', '(')                                                          \
    X(key_escape, SAPP_KEYCODE_ESCAPE, 0, 0)                                                       \
    X(key_tilde, SAPP_KEYCODE_GRAVE_ACCENT, '`', '~')                                              \
    X(key_minus, SAPP_KEYCODE_MINUS, '-', '_')                                                     \
    X(key_equal, SAPP_KEYCODE_EQUAL, '=', '+')                                                     \
    X(key_backspace, SAPP_KEYCODE_BACKSPACE, 0, 0)                                                 \
    X(key_insert, SAPP_KEYCODE_INSERT, 0, 0)                                                       \
    X(key_delete, SAPP_KEYCODE_DELETE, 0, 0)                                                       \
    X(key_tab, SAPP_KEYCODE_TAB, 0, 0)                                                             \
    X(key_left_bracket, SAPP_KEYCODE_LEFT_BRACKET, '[', '{')                                       \
    X(key_right_bracket, SAPP_KEYCODE_RIGHT_BRACKET, ']', '}')                                     \
    X(key_backslash, SAPP_KEYCODE_BACKSLASH, '\\', '|')                                            \
    X(key_semicolon, SAPP_KEYCODE_SEMICOLON, ';', ':')                                             \
    X(key_apostrophe, SAPP_KEYCODE_APOSTROPHE, '\'', '"')                                          \
    X(key_enter, SAPP_KEYCODE_ENTER, 0, 0)                                                         \
    X(key_space, SAPP_KEYCODE_SPACE, ' ', ' ')                                                     \
    X(key_comma, SAPP_KEYCODE_COMMA, ',', '<')                                                     \
    X(key_period, SAPP_KEYCODE_PERIOD, '.', '>')                                                   \
    X(key_slash, SAPP_KEYCODE_SLASH, '/', '?')                                                     \
    X(key_left_shift, SAPP_KEYCODE_LEFT_SHIFT, 0, 0)                                               \
    X(key_left_control, SAPP_KEYCODE_LEFT_CONTROL, 0, 0)                                           \
    X(key_left_alt, SAPP_KEYCODE_LEFT_ALT, 0, 0)                                                   \
    X(key_right_shift, SAPP_KEYCODE_RIGHT_SHIFT, 0, 0)                                             \
    X(key_right_control, SAPP_KEYCODE_RIGHT_CONTROL, 0, 0)                                         \
    X(key_right_alt, SAPP_KEYCODE_RIGHT_ALT, 0, 0)                                                 \
    X(key_menu, SAPP_KEYCODE_MENU, 0, 0)                                                           \
    X(key_page_up, SAPP_KEYCODE_PAGE_UP, 0, 0)                                                     \
    X(key_page_down, SAPP_KEYCODE_PAGE_DOWN, 0, 0)                                                 \
    X(key_home, SAPP_KEYCODE_HOME, 0, 0)                                                           \
    X(key_end, SAPP_KEYCODE_END, 0, 0)                                                             \
    X(key_caps_lock, SAPP_KEYCODE_CAPS_LOCK, 0, 0)                                                 \
    X(key_scroll_lock, SAPP_KEYCODE_SCROLL_LOCK, 0, 0)                                             \
    X(key_num_lock, SAPP_KEYCODE_NUM_LOCK, 0, 0)                                                   \
    X(key_print_screen, SAPP_KEYCODE_PRINT_SCREEN, 0, 0)                                           \
    X(key_f1, SAPP_KEYCODE_F1, 0, 0)                                                               \
    X(key_f2, SAPP_KEYCODE_F2, 0, 0)                                                               \
    X(key_f3, SAPP_KEYCODE_F3, 0, 0)                                                               \
    X(key_f4, SAPP_KEYCODE_F4, 0, 0)                                                               \
    X(key_f5, SAPP_KEYCODE_F5, 0, 0)                                                               \
    X(key_f6, SAPP_KEYCODE_F6, 0, 0)                                                               \
    X(key_f7, SAPP_KEYCODE_F7, 0, 0)                                                               \
    X(key_f8, SAPP_KEYCODE_F8, 0, 0)                                                               \
    X(key_f9, SAPP_KEYCODE_F9, 0, 0)                                                               \
    X(key_f10, SAPP_KEYCODE_F10, 0, 0)                                                             \
    X(key_f11, SAPP_KEYCODE_F11, 0, 0)                                                             \
    X(key_f12, SAPP_KEYCODE_F12, 0, 0)                                                             \
    X(key_f13, SAPP_KEYCODE_F13, 0, 0)                                                             \
    X(key_f14, SAPP_KEYCODE_F14, 0, 0)                                                             \
    X(key_f15, SAPP_KEYCODE_F15, 0, 0)                                                             \
    X(key_f16, SAPP_KEYCODE_F16, 0, 0)                                                             \
    X(key_f17, SAPP_KEYCODE_F17, 0, 0)                                                             \
    X(key_f18, SAPP_KEYCODE_F18, 0, 0)                                                             \
    X(key_f19, SAPP_KEYCODE_F19, 0, 0)                                                             \
    X(key_f20, SAPP_KEYCODE_F20, 0, 0)                                                             \
    X(key_f21, SAPP_KEYCODE_F21, 0, 0)                                                             \
    X(key_f22, SAPP_KEYCODE_F22, 0, 0)                                                             \
    X(key_f23, SAPP_KEYCODE_F23, 0, 0)                                                             \
    X(key_f24, SAPP_KEYCODE_F24, 0, 0)                                                             \
    X(key_f25, SAPP_KEYCODE_F25, 0, 0)                                                             \
    X(key_left, SAPP_KEYCODE_LEFT, 0, 0)                                                           \
    X(key_up, SAPP_KEYCODE_UP, 0, 0)                                                               \
    X(key_down, SAPP_KEYCODE_DOWN, 0, 0)                                                           \
    X(key_right, SAPP_KEYCODE_RIGHT, 0, 0)                                                         \
    X(keypad_0, SAPP_KEYCODE_KP_0, '0', '0')                                                       \
    X(keypad_1, SAPP_KEYCODE_KP_1, '1', '1')                                                       \
    X(keypad_2, SAPP_KEYCODE_KP_2, '2', '2')                                                       \
    X(keypad_3, SAPP_KEYCODE_KP_3, '3', '3')                                                       \
    X(keypad_4, SAPP_KEYCODE_KP_4, '4', '4')                                                       \
    X(keypad_5, SAPP_KEYCODE_KP_5, '5', '5')                                                       \
    X(keypad_6, SAPP_KEYCODE_KP_6, '6', '6')                                                       \
    X(keypad_7, SAPP_KEYCODE_KP_7, '7', '7')                                                       \
    X(keypad_8, SAPP_KEYCODE_KP_8, '8', '8')                                                       \
    X(keypad_9, SAPP_KEYCODE_KP_9, '9', '9')                                                       \
    X(keypad_decimal, SAPP_KEYCODE_KP_DECIMAL, '.', '.')                                           \
    X(keypad_divide, SAPP_KEYCODE_KP_DIVIDE, '/', '/')                                             \
    X(keypad_multiply, SAPP_KEYCODE_KP_MULTIPLY, '*', '*')                                         \
    X(keypad_subtract, SAPP_KEYCODE_KP_SUBTRACT, '-', '-')                                         \
    X(keypad_add, SAPP_KEYCODE_KP_ADD, '+', '+')                                                   \
    X(keypad_enter, SAPP_KEYCODE_KP_ENTER, 0, 0)                                                   \
    X(keypad_equal, SAPP_KEYCODE_KP_EQUAL, '=', '=')

#define KEY_ENUM_FN(enum_value, sapp_value, lo_char, hi_char) enum_value,

enum class Key { KEY_DEFS(KEY_ENUM_FN) MAX_VALUE };

struct _KeyState {
    bool down_current;
    bool down_prev;
};

class Keyboard {
  private:
    Array<_KeyState, (usize)Key::MAX_VALUE> m_keyboard_state;
    explicit Keyboard();

  public:
    bool pressed(Key key) const;
    bool released(Key key) const;
    bool down(Key key) const;
    bool up(Key key) const;

    f32 axis(Key positive, Key negative) const;

    bool process_event(const sapp_event &event);
    void refresh();

    static Keyboard &get();
};
} // namespace input

#endif
