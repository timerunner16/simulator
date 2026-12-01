/*
 *  audio/compressor.cxx
 *
 *  compressor effect implementation
 */

#include "audio/audio.hxx"
#include <cmath>

namespace audio::effects {
Compressor::Compressor(Shared<Stream> source, f32 threshold_db, f32 ratio, f32 knee_db)
    : m_source(std::move(source)), m_threshold(db_to_lin(threshold_db)),
      m_goal_threshold(db_to_lin(threshold_db)), m_ratio(ratio), m_goal_ratio(ratio),
      m_knee(db_to_lin(knee_db)), m_goal_knee(db_to_lin(knee_db)) {}

usize Compressor::read(float *buffer, usize count, usize out_channels) noexcept {
    std::lock_guard _guard(m_mutex);
    usize frames = 0;
    if (m_source)
        frames = m_source->read(buffer, count, out_channels);
    for (usize i = 0; i < frames; i++) {
        for (usize c = 0; c < out_channels; c++) {
            const f32 pre = buffer[out_channels * i + c];
            const f32 rect = std::abs(pre);
            if (rect > m_threshold - m_knee && rect < m_threshold + m_knee) {
                buffer[out_channels * i + c] = std::copysign(
                    rect + (1.f / m_ratio - 1.f) * std::pow(rect - m_threshold + m_knee, 2.f) /
                               (4.f * m_knee),
                    pre);
            } else if (rect >= m_threshold + m_knee) {
                const f32 comp = std::copysign(m_threshold + (rect - m_threshold) / m_ratio, pre);
                buffer[out_channels * i + c] = comp;
            } else if (rect <= m_threshold - m_knee) {
                buffer[out_channels * i + c] = pre;
            }
        }
        m_threshold += (m_goal_threshold - m_threshold) * 100.f / SAMPLE_RATE;
        m_ratio += (m_goal_ratio - m_ratio) * 100.f / SAMPLE_RATE;
        m_knee += (m_goal_knee - m_knee) * 100.f / SAMPLE_RATE;
    }
    return frames;
}

void Compressor::set_threshold(f32 threshold_db) noexcept {
    std::lock_guard _guard(m_mutex);
    m_goal_threshold = db_to_lin(threshold_db);
}

void Compressor::set_ratio(f32 ratio) noexcept {
    std::lock_guard _guard(m_mutex);
    m_goal_ratio = ratio;
}

void Compressor::set_knee(f32 knee_db) noexcept {
    std::lock_guard _guard(m_mutex);
    m_goal_knee = db_to_lin(knee_db);
}

f32 Compressor::get_threshold() noexcept {
    std::lock_guard _guard(m_mutex);
    return lin_to_db(m_threshold);
}

f32 Compressor::get_ratio() noexcept {
    std::lock_guard _guard(m_mutex);
    return m_ratio;
}

f32 Compressor::get_knee() noexcept {
    std::lock_guard _guard(m_mutex);
    return lin_to_db(m_knee);
}

Shared<Compressor> Compressor::of(Shared<Stream> source, f32 threshold_db, f32 ratio, f32 knee_db) {
    return Shared<Compressor>::create(std::move(source), threshold_db, ratio, knee_db);
}
} // namespace audio::effects
