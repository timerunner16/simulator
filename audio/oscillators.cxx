/*
 *  audio/oscillators.cxx
 *
 *  oscillator implementations
 */

#include "audio/audio.hxx"

#include <cmath>
#include <numbers>

namespace audio {
namespace util {
Oscillator::Oscillator(f32 freq, f32 phase, f32 amp) noexcept
    : m_off(2.f * std::numbers::pi_v<f32> / SAMPLE_RATE),
      m_max(2.f * std::numbers::pi_v<f32> * 1.f / freq), m_phase(phase), m_amp(amp) {}

f32 SineOscillator::next() noexcept {
    m_phase += m_off;
    if (m_phase >= m_max)
        m_phase -= m_max;
    return std::sin(2.f * std::numbers::pi_v<f32> * m_phase / m_max) * m_amp;
}

f32 SawtoothOscillator::next() noexcept {
    m_phase += m_off;
    if (m_phase >= m_max)
        m_phase -= m_max;
    f32 t_p = m_phase / m_max;
    return (2.f * (t_p - std::floor(0.5f + t_p))) * m_amp;
}

f32 SquareOscillator::next() noexcept {
    m_phase += m_off;
    if (m_phase >= m_max)
        m_phase -= m_max;
    return (m_phase / m_max > 0.5f ? -1.f : 1.f) * m_amp;
}

f32 TriangleOscillator::next() noexcept {
    m_phase += m_off;
    if (m_phase >= m_max)
        m_phase -= m_max;
    f32 t_p = m_phase / m_max;
    return m_amp * (4.f * std::abs(t_p + 1.f / 4.f - std::floor(t_p + 3.f / 4.f)) - 1.f);
}
} // namespace util
} // namespace audio
