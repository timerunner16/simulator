/*
 *  audio/pause.cxx
 *
 *  pause effect implementation
 */

#include "audio/audio.hxx"

namespace audio::effects {
Pause::Pause(Shared<Stream> source, bool paused) : m_source(std::move(source)), m_paused(paused) {}

usize Pause::read(float *buffer, usize count) noexcept {
    std::lock_guard _guard(m_mutex);
    if (m_paused) {
        std::fill(buffer, buffer + count, 0.f);
        m_gain = 0.f;
        return count;
    } else {
        usize samples = 0;
        if (m_source)
            samples = m_source->read(buffer, count);
        for (usize i = 0; i < samples; i++) {
            buffer[i] *= m_gain;
            m_gain += (1 - m_gain) * 1 / 441.f;
        }
        return samples;
    }
}

void Pause::toggle() {
    std::lock_guard _guard(m_mutex);
    m_paused = !m_paused;
}

void Pause::set_paused(bool paused) {
    std::lock_guard _guard(m_mutex);
    m_paused = paused;
}

bool Pause::is_paused() {
    std::lock_guard _guard(m_mutex);
    return m_paused;
}

Shared<Pause> Pause::of(Shared<Stream> source, bool paused) {
    return Shared<Pause>::create(std::move(source), paused);
}
} // namespace audio::effects
