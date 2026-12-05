/*
 *  input/keyboard.hxx
 *
 *  keyboard input device
 */

#include <core/core.hxx>

#include "sokol_app.h"

#ifndef simulator_input_keyboard_hxx
#define simulator_input_keyboard_hxx

namespace input {
using namespace core;

#define KEY_DEFS(FN)                                                                               \
    FN(A, SAPP_KEYCODE_A, 'a', 'A')                                                                \
    FN(B, SAPP_KEYCODE_B, 'b', 'B')                                                                \
    FN(C, SAPP_KEYCODE_C, 'c', 'C')                                                                \
    FN(D, SAPP_KEYCODE_D, 'd', 'D')                                                                \
    FN(E, SAPP_KEYCODE_E, 'e', 'E')                                                                \
    FN(F, SAPP_KEYCODE_F, 'f', 'F')                                                                \
    FN(G, SAPP_KEYCODE_G, 'g', 'G')                                                                \
    FN(H, SAPP_KEYCODE_H, 'h', 'H')                                                                \
    FN(I, SAPP_KEYCODE_I, 'i', 'I')                                                                \
    FN(J, SAPP_KEYCODE_J, 'j', 'J')                                                                \
    FN(K, SAPP_KEYCODE_K, 'k', 'K')                                                                \
    FN(L, SAPP_KEYCODE_L, 'l', 'L')                                                                \
    FN(M, SAPP_KEYCODE_M, 'm', 'M')                                                                \
    FN(N, SAPP_KEYCODE_N, 'n', 'N')                                                                \
    FN(O, SAPP_KEYCODE_O, 'o', 'O')                                                                \
    FN(P, SAPP_KEYCODE_P, 'p', 'P')                                                                \
    FN(Q, SAPP_KEYCODE_Q, 'q', 'Q')                                                                \
    FN(R, SAPP_KEYCODE_R, 'r', 'R')                                                                \
    FN(S, SAPP_KEYCODE_S, 's', 'S')                                                                \
    FN(T, SAPP_KEYCODE_T, 't', 'T')                                                                \
    FN(U, SAPP_KEYCODE_U, 'u', 'U')                                                                \
    FN(V, SAPP_KEYCODE_V, 'v', 'V')                                                                \
    FN(W, SAPP_KEYCODE_W, 'w', 'W')                                                                \
    FN(X, SAPP_KEYCODE_X, 'x', 'X')                                                                \
    FN(Y, SAPP_KEYCODE_Y, 'y', 'Y')                                                                \
    FN(Z, SAPP_KEYCODE_Z, 'z', 'Z')                                                                \
    FN(N0, SAPP_KEYCODE_0, '0', ')')                                                               \
    FN(N1, SAPP_KEYCODE_1, '1', '!')                                                               \
    FN(N2, SAPP_KEYCODE_2, '2', '@')                                                               \
    FN(N3, SAPP_KEYCODE_3, '3', '#')                                                               \
    FN(N4, SAPP_KEYCODE_4, '4', '$')                                                               \
    FN(N5, SAPP_KEYCODE_5, '5', '%')                                                               \
    FN(N6, SAPP_KEYCODE_6, '6', '^')                                                               \
    FN(N7, SAPP_KEYCODE_7, '7', '&')                                                               \
    FN(N8, SAPP_KEYCODE_8, '8', '*')                                                               \
    FN(N9, SAPP_KEYCODE_9, '9', '(')                                                               \
    FN(Escape, SAPP_KEYCODE_ESCAPE, 0, 0)                                                          \
    FN(Tilde, SAPP_KEYCODE_GRAVE_ACCENT, '`', '~')                                                 \
    FN(Minus, SAPP_KEYCODE_MINUS, '-', '_')                                                        \
    FN(Equal, SAPP_KEYCODE_EQUAL, '=', '+')                                                        \
    FN(Backspace, SAPP_KEYCODE_BACKSPACE, 0, 0)                                                    \
    FN(Insert, SAPP_KEYCODE_INSERT, 0, 0)                                                          \
    FN(Delete, SAPP_KEYCODE_DELETE, 0, 0)                                                          \
    FN(Tab, SAPP_KEYCODE_TAB, 0, 0)                                                                \
    FN(LeftBracket, SAPP_KEYCODE_LEFT_BRACKET, '[', '{')                                           \
    FN(RightBracket, SAPP_KEYCODE_RIGHT_BRACKET, ']', '}')                                         \
    FN(Backslash, SAPP_KEYCODE_BACKSLASH, '\\', '|')                                               \
    FN(Semicolon, SAPP_KEYCODE_SEMICOLON, ';', ':')                                                \
    FN(Apostrophe, SAPP_KEYCODE_APOSTROPHE, '\'', '"')                                             \
    FN(Enter, SAPP_KEYCODE_ENTER, 0, 0)                                                            \
    FN(Space, SAPP_KEYCODE_SPACE, ' ', ' ')                                                        \
    FN(Comma, SAPP_KEYCODE_COMMA, ',', '<')                                                        \
    FN(Period, SAPP_KEYCODE_PERIOD, '.', '>')                                                      \
    FN(Slash, SAPP_KEYCODE_SLASH, '/', '?')                                                        \
    FN(LeftShift, SAPP_KEYCODE_LEFT_SHIFT, 0, 0)                                                   \
    FN(LeftControl, SAPP_KEYCODE_LEFT_CONTROL, 0, 0)                                               \
    FN(LeftAlt, SAPP_KEYCODE_LEFT_ALT, 0, 0)                                                       \
    FN(RightShift, SAPP_KEYCODE_RIGHT_SHIFT, 0, 0)                                                 \
    FN(RightControl, SAPP_KEYCODE_RIGHT_CONTROL, 0, 0)                                             \
    FN(RightAlt, SAPP_KEYCODE_RIGHT_ALT, 0, 0)                                                     \
    FN(Menu, SAPP_KEYCODE_MENU, 0, 0)                                                              \
    FN(PageUp, SAPP_KEYCODE_PAGE_UP, 0, 0)                                                         \
    FN(PageDown, SAPP_KEYCODE_PAGE_DOWN, 0, 0)                                                     \
    FN(Home, SAPP_KEYCODE_HOME, 0, 0)                                                              \
    FN(End, SAPP_KEYCODE_END, 0, 0)                                                                \
    FN(CapsLock, SAPP_KEYCODE_CAPS_LOCK, 0, 0)                                                     \
    FN(ScrollLock, SAPP_KEYCODE_SCROLL_LOCK, 0, 0)                                                 \
    FN(NumLock, SAPP_KEYCODE_NUM_LOCK, 0, 0)                                                       \
    FN(PrintScreen, SAPP_KEYCODE_PRINT_SCREEN, 0, 0)                                               \
    FN(F1, SAPP_KEYCODE_F1, 0, 0)                                                                  \
    FN(F2, SAPP_KEYCODE_F2, 0, 0)                                                                  \
    FN(F3, SAPP_KEYCODE_F3, 0, 0)                                                                  \
    FN(F4, SAPP_KEYCODE_F4, 0, 0)                                                                  \
    FN(F5, SAPP_KEYCODE_F5, 0, 0)                                                                  \
    FN(F6, SAPP_KEYCODE_F6, 0, 0)                                                                  \
    FN(F7, SAPP_KEYCODE_F7, 0, 0)                                                                  \
    FN(F8, SAPP_KEYCODE_F8, 0, 0)                                                                  \
    FN(F9, SAPP_KEYCODE_F9, 0, 0)                                                                  \
    FN(F10, SAPP_KEYCODE_F10, 0, 0)                                                                \
    FN(F11, SAPP_KEYCODE_F11, 0, 0)                                                                \
    FN(F12, SAPP_KEYCODE_F12, 0, 0)                                                                \
    FN(F13, SAPP_KEYCODE_F13, 0, 0)                                                                \
    FN(F14, SAPP_KEYCODE_F14, 0, 0)                                                                \
    FN(F15, SAPP_KEYCODE_F15, 0, 0)                                                                \
    FN(F16, SAPP_KEYCODE_F16, 0, 0)                                                                \
    FN(F17, SAPP_KEYCODE_F17, 0, 0)                                                                \
    FN(F18, SAPP_KEYCODE_F18, 0, 0)                                                                \
    FN(F19, SAPP_KEYCODE_F19, 0, 0)                                                                \
    FN(F20, SAPP_KEYCODE_F20, 0, 0)                                                                \
    FN(F21, SAPP_KEYCODE_F21, 0, 0)                                                                \
    FN(F22, SAPP_KEYCODE_F22, 0, 0)                                                                \
    FN(F23, SAPP_KEYCODE_F23, 0, 0)                                                                \
    FN(F24, SAPP_KEYCODE_F24, 0, 0)                                                                \
    FN(F25, SAPP_KEYCODE_F25, 0, 0)                                                                \
    FN(Left, SAPP_KEYCODE_LEFT, 0, 0)                                                              \
    FN(Up, SAPP_KEYCODE_UP, 0, 0)                                                                  \
    FN(Down, SAPP_KEYCODE_DOWN, 0, 0)                                                              \
    FN(Right, SAPP_KEYCODE_RIGHT, 0, 0)                                                            \
    FN(KeypadN0, SAPP_KEYCODE_KP_0, '0', '0')                                                      \
    FN(KeypadN1, SAPP_KEYCODE_KP_1, '1', '1')                                                      \
    FN(KeypadN2, SAPP_KEYCODE_KP_2, '2', '2')                                                      \
    FN(KeypadN3, SAPP_KEYCODE_KP_3, '3', '3')                                                      \
    FN(KeypadN4, SAPP_KEYCODE_KP_4, '4', '4')                                                      \
    FN(KeypadN5, SAPP_KEYCODE_KP_5, '5', '5')                                                      \
    FN(KeypadN6, SAPP_KEYCODE_KP_6, '6', '6')                                                      \
    FN(KeypadN7, SAPP_KEYCODE_KP_7, '7', '7')                                                      \
    FN(KeypadN8, SAPP_KEYCODE_KP_8, '8', '8')                                                      \
    FN(KeypadN9, SAPP_KEYCODE_KP_9, '9', '9')                                                      \
    FN(KeypadDecimal, SAPP_KEYCODE_KP_DECIMAL, '.', '.')                                           \
    FN(KeypadDivide, SAPP_KEYCODE_KP_DIVIDE, '/', '/')                                             \
    FN(KeypadMultiply, SAPP_KEYCODE_KP_MULTIPLY, '*', '*')                                         \
    FN(KeypadSubtract, SAPP_KEYCODE_KP_SUBTRACT, '-', '-')                                         \
    FN(KeypadAdd, SAPP_KEYCODE_KP_ADD, '+', '+')                                                   \
    FN(KeypadEnter, SAPP_KEYCODE_KP_ENTER, 0, 0)                                                   \
    FN(KeypadEqual, SAPP_KEYCODE_KP_EQUAL, '=', '=')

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
