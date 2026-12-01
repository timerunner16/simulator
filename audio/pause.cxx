/*
 *  audio/pause.cxx
 *
 *  pause effect implementation
 */

#include "audio/audio.hxx"

namespace audio::effects {
Pause::Pause(Shared<Stream> source, bool paused) : m_source(std::move(source)), m_paused(paused) {}

usize Pause::read(float *buffer, usize count, usize out_channels) noexcept {
    std::lock_guard _guard(m_mutex);
    if (m_paused) {
        std::fill(buffer, buffer + count * out_channels, 0.f);
        m_gain = 0.f;
        return count;
    } else {
        usize frames = 0;
        if (m_source)
            frames = m_source->read(buffer, count, out_channels);
        for (usize i = 0; i < frames; i++) {
            for (usize c = 0; c < out_channels; c++)
                buffer[out_channels * i + c] *= m_gain;
            m_gain += (1 - m_gain) * 100 / SAMPLE_RATE;
        }
        return frames;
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
