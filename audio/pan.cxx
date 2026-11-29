/*
 *  audio/pan.cxx
 *
 *  pan effect implementation
 */

#include "audio/audio.hxx"
#include <cmath>
#include <numbers>

namespace audio::effects {
Pan::Pan(Shared<Stream> source, f32 pan)
    : m_source(std::move(source)), m_pan(pan), m_goal_pan(pan) {}

usize Pan::read(float *buffer, usize count, usize out_channels) noexcept {
    std::lock_guard _guard(m_mutex);
    usize frames = 0;
    if (m_source)
        frames = m_source->read(buffer, count, out_channels);
    if (out_channels == 2) {
        for (usize i = 0; i < frames; i++) {
            buffer[2 * i + 0] *= std::cos(m_pan * std::numbers::pi_v<f32> / 2.f);
            buffer[2 * i + 1] *= std::sin(m_pan * std::numbers::pi_v<f32> / 2.f);
            m_pan = m_pan + (m_goal_pan - m_pan) * 100 / SAMPLE_RATE;
        }
    }
    return frames;
}

void Pan::set_pan(f32 pan) noexcept {
    std::lock_guard _guard(m_mutex);
    m_goal_pan = pan;
}

f32 Pan::get_pan() noexcept {
    std::lock_guard _guard(m_mutex);
    return m_pan;
}

Shared<Pan> Pan::of(Shared<Stream> source, f32 pan) {
    return Shared<Pan>::create(std::move(source), pan);
}
} // namespace audio::effects
