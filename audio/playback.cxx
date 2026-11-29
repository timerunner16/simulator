/*
 *  audio/playback.cxx
 *
 *  playback implementation
 */

#include "audio/audio.hxx"

namespace audio::playback {
Playback::Playback(Vector<f32> &&data) : m_data(std::move(data)), m_head(0) {}

usize Playback::read(f32 *buffer, usize count, usize out_channels) noexcept {
    std::lock_guard _guard(m_mutex);
    usize frames = 0;
    while (frames < count && m_head < m_data.size()) {
        for (usize c = 0; c < out_channels; c++)
            buffer[out_channels * frames + c] = m_data[m_head];
        m_head++;
        frames++;
    }
    return frames;
}

Shared<Playback> Playback::from(const PlaybackData &data) noexcept {
    auto samples = Vector<f32>(data.samples.size() / data.in_channels);
    for (usize i = 0; i < samples.size(); i++) {
        samples[i] = 0.f;
        for (usize c = 0; c < data.in_channels; c++) {
            samples[i] += data.samples[data.in_channels * i + c];
        }
        samples[i] /= data.in_channels;
    }

    return Shared<Playback>(new Playback(std::move(samples)));
}
} // namespace audio::playback
