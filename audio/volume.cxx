/*
 *  audio/volume.cxx
 *
 *  volume effect implementation
 */

#include "audio/audio.hxx"

namespace audio::effects {
Volume::Volume(Shared<Stream> source, f32 volume)
    : m_source(std::move(source)), m_gain(volume), m_goal_gain(volume) {}

usize Volume::read(float *buffer, usize count, usize out_channels) noexcept {
    std::lock_guard _guard(m_mutex);
    usize frames = 0;
    if (m_source)
        frames = m_source->read(buffer, count, out_channels);
    for (usize i = 0; i < frames; i++) {
        for (usize c = 0; c < out_channels; c++)
            buffer[out_channels * i + c] *= m_gain;
        m_gain = m_gain + (m_goal_gain - m_gain) * 1 / 441.f;
    }
    return frames;
}

void Volume::set_gain(f32 volume) {
    std::lock_guard _guard(m_mutex);
    m_goal_gain = volume;
}

f32 Volume::get_gain() {
    std::lock_guard _guard(m_mutex);
    return m_gain;
}

Shared<Volume> Volume::of(Shared<Stream> source, f32 volume) {
    return Shared<Volume>::create(std::move(source), volume);
}
} // namespace audio::effects
