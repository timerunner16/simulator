/*
 *  input/input.cxx
 *
 *  primary input lib source
 */

#include <core/core.hxx>

#include "input/input.hxx"

#include "sokol_app.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#endif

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

#ifdef __EMSCRIPTEN__
Gamepad::Gamepad(u32 id) : m_id(id), m_connected(false), m_button_states() {}

bool Gamepad::connected() const {
    return m_connected;
}

bool Gamepad::pressed(ButtonName button) const {
    return m_button_states[(usize)button].down_current && !m_button_states[(usize)button].down_prev;
}

bool Gamepad::released(ButtonName button) const {
    return !m_button_states[(usize)button].down_current && m_button_states[(usize)button].down_prev;
}

bool Gamepad::down(ButtonName button) const {
    return m_button_states[(usize)button].down_current;
}

bool Gamepad::up(ButtonName button) const {
    return !m_button_states[(usize)button].down_current;
}

f32 Gamepad::axis(AxisName axis) const {
    return m_axis_states[(usize)axis];
}

void Gamepad::refresh() {
    if (emscripten_sample_gamepad_data() != EMSCRIPTEN_RESULT_SUCCESS)
        return;
    EmscriptenGamepadEvent event;
    if (emscripten_get_gamepad_status(m_id, &event) != EMSCRIPTEN_RESULT_SUCCESS)
        return;
    for (_ButtonState &button_state : m_button_states) {
        button_state.down_current = false;
        button_state.down_prev = button_state.down_current;
    }
    for (f32 &axis_state : m_axis_states)
        axis_state = 0.f;
    m_connected = event.connected;
    for (usize i = 0; i < 64; i++) {
        m_button_states[i].down_current = event.digitalButton[i];
        m_axis_states[i] = event.axis[i];
    }
}

Gamepad &Gamepad::get(u32 gamepad_id) {
    static Gamepad gamepads[8] = {Gamepad(0), Gamepad(1), Gamepad(2), Gamepad(3),
                                  Gamepad(4), Gamepad(5), Gamepad(6), Gamepad(7)};
    return gamepads[gamepad_id];
}
#else
Gamepad::Gamepad(u32 id) : m_id(id), m_connected(false), m_button_states() {}

bool Gamepad::connected() const {
    return false;
}

bool Gamepad::pressed(ButtonName button) const {
    return false;
}

bool Gamepad::released(ButtonName button) const {
    return false;
}

bool Gamepad::down(ButtonName button) const {
    return false;
}

bool Gamepad::up(ButtonName button) const {
    return false;
}

f32 Gamepad::axis(AxisName axis) const {
    return 0.f;
}

void Gamepad::refresh() {}

Gamepad &Gamepad::get(u32 gamepad_id) {
    static Gamepad gamepads[8] = {Gamepad(0), Gamepad(1), Gamepad(2), Gamepad(3),
                                  Gamepad(4), Gamepad(5), Gamepad(6), Gamepad(7)};
    return gamepads[gamepad_id];
}
#endif
} // namespace input
