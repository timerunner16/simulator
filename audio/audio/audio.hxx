/*
 *  audio/audio.hxx
 *
 *  primary audio lib header
 */

#ifndef simulator_audio_audio_hxx
#define simulator_audio_audio_hxx

#include <algorithm>
#include <cmath>
#include <core/core.hxx>
#include <mutex>
#include <numbers>

namespace audio {
using namespace core;

constexpr usize SAMPLE_RATE = 44100;
constexpr usize BUFFER_SIZE = 2048;

class Stream {
  public:
    virtual usize read(float *data, usize count) noexcept = 0;

    virtual ~Stream() {}
};

class Channel {
  private:
    std::mutex m_mutex;
    Shared<Stream> m_stream = nullptr;

  public:
    Channel() noexcept : m_stream(nullptr) {}

    Channel(Shared<Stream> stream) noexcept : m_stream(std::move(stream)) {}

    void stop() noexcept {
        std::lock_guard _guard(m_mutex);
        replace(nullptr);
    }

    void replace(Unique<Stream> &&new_stream) noexcept {
        std::lock_guard _guard(m_mutex);
        m_stream = std::move(new_stream);
    }

    Shared<Stream> get_stream() noexcept {
        return m_stream;
    }
};

namespace util {
class SineOscillator {
  private:
    const f32 m_off;
    const f32 m_max;
    const f32 m_amp;
    f32 m_phase;

  public:
    SineOscillator(f32 freq, f32 phase, f32 amp) noexcept
        : m_off(2.f * std::numbers::pi_v<f32> / SAMPLE_RATE),
          m_max(2.f * std::numbers::pi_v<f32> * 1.f / freq), m_phase(phase), m_amp(amp) {}

    f32 next() noexcept {
        m_phase += m_off;
        if (m_phase >= m_max)
            m_phase -= m_max;
        return std::sin(2.f * std::numbers::pi_v<f32> * m_phase / m_max) * m_amp;
    }
};

class SawtoothOscillator {
  private:
    const f32 m_off;
    const f32 m_amp;
    const f32 m_max;
    f32 m_phase;

  public:
    SawtoothOscillator(f32 freq, f32 phase, f32 amp) noexcept
        : m_off(2.f * std::numbers::pi_v<f32> / SAMPLE_RATE),
          m_max(2.f * std::numbers::pi_v<f32> * 1.f / freq), m_phase(phase), m_amp(amp) {}

    f32 next() noexcept {
        m_phase += m_off;
        if (m_phase >= m_max)
            m_phase -= m_max;
        f32 t_p = m_phase / m_max;
        return (2.f * (t_p - std::floor(0.5f + t_p))) * m_amp;
    }
};

class SquareOscillator {
  private:
    const f32 m_off;
    const f32 m_max;
    const f32 m_amp;
    f32 m_phase;

  public:
    SquareOscillator(f32 freq, f32 phase, f32 amp) noexcept
        : m_off(2.f * std::numbers::pi_v<f32> / SAMPLE_RATE),
          m_max(2.f * std::numbers::pi_v<f32> * 1.f / freq), m_phase(phase), m_amp(amp) {}

    f32 next() noexcept {
        m_phase += m_off;
        if (m_phase >= m_max)
            m_phase -= m_max;
        return (m_phase / m_max > 0.5f ? -1.f : 1.f) * m_amp;
    }
};

class TriangleOscillator {
  private:
    const f32 m_off;
    const f32 m_max;
    const f32 m_amp;
    f32 m_phase;

  public:
    TriangleOscillator(f32 freq, f32 phase, f32 amp) noexcept
        : m_off(2.f * std::numbers::pi_v<f32> / SAMPLE_RATE),
          m_max(2.f * std::numbers::pi_v<f32> * 1.f / freq), m_phase(phase), m_amp(amp) {}

    f32 next() noexcept {
        m_phase += m_off;
        if (m_phase >= m_max)
            m_phase -= m_max;
        f32 t_p = m_phase / m_max;
        return m_amp * (4.f * std::abs(t_p + 1.f / 4.f - std::floor(t_p + 3.f / 4.f)) - 1.f);
    }
};
}; // namespace util

namespace generators {
template <typename Osc> class Wave : public Stream {
  private:
    std::mutex m_mutex;
    Osc m_oscillator;

  public:
    Wave(f32 freq, f32 phase, f32 amp) noexcept : m_oscillator(Osc(freq, phase, amp)) {}

    usize read(f32 *samples, usize count) noexcept {
        std::lock_guard _guard(m_mutex);
        for (usize i = 0; i < count; i++)
            samples[i] = m_oscillator.next();
        return count;
    }
};

using SineWave = Wave<util::SineOscillator>;
using SawtoothWave = Wave<util::SawtoothOscillator>;
using SquareWave = Wave<util::SquareOscillator>;
using TriangleWave = Wave<util::TriangleOscillator>;
}; // namespace generators

namespace effects {
class Mixer : public Stream {
  private:
    std::mutex m_mutex;
    Vector<Shared<Channel>> m_channels;
    Vector<f32> m_buffer;

  public:
    Shared<Channel> add(Shared<Stream> source) noexcept {
        std::lock_guard _guard(m_mutex);
        Shared<Channel> channel = Shared<Channel>::create(source);
        m_channels.push_back(channel);
        return channel;
    }

    usize read(float *buffer, usize count) noexcept {
        std::lock_guard _guard(m_mutex);
        m_buffer.resize(count);
        std::fill(buffer, buffer + count, 0.f);

        for (auto &channel : m_channels) {
            auto stream = channel->get_stream();
            usize read = 0;
            if (stream) {
                read = stream->read(m_buffer.data(), count);
                for (usize i = 0; i < read; i++)
                    buffer[i] += m_buffer[i];
                if (read == 0)
                    channel->stop();
            }
        }

        std::erase_if(m_channels, [](Shared<Channel> channel) {
            return !channel || channel->get_stream() == nullptr;
        });

        return count;
    }
};

class Pause : public Stream {
  private:
    std::mutex m_mutex;
    Shared<Stream> m_source;

    bool m_paused;
    f32 m_gain;

  public:
    Pause(Shared<Stream> source, bool paused) : m_source(std::move(source)), m_paused(paused) {}

    usize read(float *buffer, usize count) noexcept {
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

    void toggle() {
        std::lock_guard _guard(m_mutex);
        m_paused = !m_paused;
    }

    void set_paused(bool paused) {
        std::lock_guard _guard(m_mutex);
        m_paused = paused;
    }

    bool is_paused() {
        std::lock_guard _guard(m_mutex);
        return m_paused;
    }

    static Shared<Pause> of(Shared<Stream> source, bool paused) {
        return Shared<Pause>::create(std::move(source), paused);
    }
};

class Volume : public Stream {
  private:
    Shared<Stream> m_source;

    f32 m_gain;
    f32 m_goal_gain;

  public:
    Volume(Shared<Stream> source, f32 volume)
        : m_source(std::move(source)), m_gain(volume), m_goal_gain(volume) {}

    usize read(float *buffer, usize count) noexcept {
        usize samples = 0;
        if (m_source)
            samples = m_source->read(buffer, count);
        for (usize i = 0; i < samples; i++) {
            buffer[i] *= m_gain;
            m_gain = m_gain + (m_goal_gain - m_gain) * 1 / 441.f;
        }
        return samples;
    }

    void set_gain(f32 volume) {
        m_goal_gain = volume;
    }

    f32 get_gain() {
        return m_gain;
    }

    static Shared<Volume> of(Shared<Stream> source, f32 volume) {
        return Shared<Volume>::create(std::move(source), volume);
    }
};
}; // namespace effects

#define INIT_ERROR(X)                                                                              \
    X(already_initialized, 1, "audio already initialized")                                         \
    X(audio_failed, 2, "sokol audio failed to initialize")
DEFINE_ERRCODE(InitError, INIT_ERROR, 1, audio)
#undef INIT_ERROR

#define CLEANUP_ERROR(X) X(not_initialized, 1, "cleanup while audio not initialized")
DEFINE_ERRCODE(CleanupError, CLEANUP_ERROR, 1, audio)
#undef CLEANUP_ERROR

Result<void> init();
Result<void> cleanup();

void set_output(Shared<Channel> channel);

Vector<float> get_output();
} // namespace audio

#endif
