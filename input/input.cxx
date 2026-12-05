/*
 *  input/input.cxx
 *
 *  primary input lib source
 */

#include <core/core.hxx>

#include "input/input.hxx"

#include "sokol_app.h"

namespace input {
using namespace core;

#define KEY_LOCHAR_FN(enum_value, sapp_value, lo_char, hi_char)                                    \
    case Key::enum_value :                                                                         \
        return lo_char;

#define KEY_HICHAR_FN(enum_value, sapp_value, lo_char, hi_char)                                    \
    case Key::enum_value :                                                                         \
        return hi_char;

#define KEYCODE_KEY_FN(enum_value, sapp_value, lo_char, hi_char)                                   \
    case sapp_value :                                                                              \
        return Key::enum_value;

static Option<Key> keycode_to_key(sapp_keycode key_code) {
    switch (key_code) {
        KEY_DEFS(KEYCODE_KEY_FN)
    default :
        return {};
    }
}

bool Keyboard::pressed(Key key) const {
    return m_keyboard_state.at((usize)key).down_current &&
           !m_keyboard_state.at((usize)key).down_prev;
}

bool Keyboard::released(Key key) const {
    return !m_keyboard_state.at((usize)key).down_current &&
           m_keyboard_state.at((usize)key).down_prev;
}

bool Keyboard::down(Key key) const {
    return m_keyboard_state.at((usize)key).down_current;
}

bool Keyboard::up(Key key) const {
    return !m_keyboard_state.at((usize)key).down_current;
}

f32 Keyboard::axis(Key positive, Key negative) const {
    return m_keyboard_state.at((usize)positive).down_current -
           m_keyboard_state.at((usize)negative).down_current;
}

bool Keyboard::process_event(const sapp_event &event) {
    if (event.type != SAPP_EVENTTYPE_KEY_DOWN && event.type != SAPP_EVENTTYPE_KEY_UP)
        return false;
    Option<Key> key = keycode_to_key(event.key_code);
    if (key) {
        m_keyboard_state[(usize)key.unwrap()].down_current = event.type == SAPP_EVENTTYPE_KEY_DOWN;
    }
    sapp_consume_event();
    return true;
}

void Keyboard::refresh() {
    for (_KeyState &key_state : m_keyboard_state)
        key_state.down_prev = key_state.down_current;
}

Keyboard::Keyboard() : m_keyboard_state() {}

Keyboard &Keyboard::get() {
    static Keyboard keyboard;
    return keyboard;
}
} // namespace input
