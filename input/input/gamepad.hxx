/*
 *  input/gamepad.hxx
 *
 *  gamepad input class (web target only)
 */

#ifndef simulator_input_gamepad_hxx
#define simulator_input_gamepad_hxx

#include <core/core.hxx>

namespace input {
using namespace core;

enum class ButtonName {
    RightBottom = 0,
    RightRight = 1,
    RightLeft = 2,
    RightTop = 3,
    TopFrontLeft = 4,
    TopFrontRight = 5,
    TopBackLeft = 6,
    TopBackRight = 7,
    CenterLeft = 8,
    CenterRight = 9,
    LeftStick = 10,
    RightStick = 11,
    LeftTop = 12,
    LeftBottom = 13,
    LeftLeft = 14,
    LeftRight = 15,
    CenterCenter = 16,
};

enum class AxisName {
    LeftHorizontal = 0,
    LeftVertical = 1,
    RightHorizontal = 2,
    RightVertical = 3,
};

struct _ButtonState {
    bool down_current;
    bool down_prev;
};

class Gamepad {
  private:
    u32 m_id;
    Array<_ButtonState, 64> m_button_states;
    Array<f32, 64> m_axis_states;
    bool m_connected;

    explicit Gamepad(u32 id);

  public:
    bool connected() const;

    bool pressed(ButtonName button) const;
    bool released(ButtonName button) const;
    bool down(ButtonName button) const;
    bool up(ButtonName button) const;

    f32 axis(AxisName axis) const;

    void refresh();

    static Gamepad &get(u32 gamepad_id);
};
} // namespace input

#endif
