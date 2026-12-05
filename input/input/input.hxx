/*
 *  input/input.hxx
 *
 *  primary input lib header
 */

/* EXAMPLE USAGE

#include <core/core.hxx>
#include <input/input.hxx>

void process() {
    input::Keyboard keyboard;
    input::Mouse mouse;

    input::Gamepad gamepad;

    if (keyboard.key_pressed(inputs::keys::Space) ||
            mouse.button_pressed(inputs::mouse_buttons::left) ||
            gamepad.button_pressed(inputs::gamepad_buttons::A))
        std::println("OK pressed");
    if (keyboard.key_pressed(inputs::keys::Backspace) ||
            mouse.button_pressed(inputs::mouse_buttons::right) ||
            gamepad.button_pressed(inputs::gamepad_buttons::B))
        std::println("Back pressed");
}

 */

#include <core/core.hxx>

#ifndef simulator_input_input_hxx
#define simulator_input_input_hxx

#include "raw_input.hxx"

#include "keyboard.hxx"

#endif
