/*
 *  input/raw_input.hxx
 *
 *  raw input device (id)
 */

#include <core/core.hxx>

#include "sokol_app.h"

#ifndef simulator_input_raw_input_hxx
#define simulator_input_raw_input_hxx

namespace input {
using namespace core;

class InputBackend {
  public:
    virtual bool pressed(u32 id) const = 0;
    virtual bool released(u32 id) const = 0;
    virtual bool down(u32 id) const = 0;
    virtual bool up(u32 id) const = 0;

    virtual f32 axis(u32 id) const = 0;

    virtual bool process_event(sapp_event &event) = 0;
    virtual void refresh() = 0;
};

class RawInputDevice {
  protected:
    Unique<InputBackend> m_backend;

  public:
    bool pressed(u32 id) const;
    bool released(u32 id) const;
    bool down(u32 id) const;
    bool up(u32 id) const;

    f32 axis(u32 id) const;

    bool process_event(sapp_event &event);
    void refresh();
};
} // namespace input

#endif
