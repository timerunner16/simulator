/*
 *  audio/volume.cxx
 *
 *  volume effect implementation
 */

#include "audio/audio.hxx"

namespace audio::effects {
Volume::Volume(Shared<Stream> source, f32 volume)
    : m_source(std::move(source)), m_gain(volume), m_goal_gain(volume) {}

usize Volume::read(float *buffer, usize count) noexcept {
    usize samples = 0;
    if (m_source)
        samples = m_source->read(buffer, count);
    for (usize i = 0; i < samples; i++) {
        buffer[i] *= m_gain;
        m_gain = m_gain + (m_goal_gain - m_gain) * 1 / 441.f;
    }
    return samples;
}

void Volume::set_gain(f32 volume) {
    m_goal_gain = volume;
}

f32 Volume::get_gain() {
    return m_gain;
}

Shared<Volume> Volume::of(Shared<Stream> source, f32 volume) {
    return Shared<Volume>::create(std::move(source), volume);
}
} // namespace audio::effects
