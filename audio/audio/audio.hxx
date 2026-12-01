/*
 *  audio/audio.hxx
 *
 *  primary audio lib header
 */

#ifndef simulator_audio_audio_hxx
#define simulator_audio_audio_hxx

#include <cmath>
#include <core/core.hxx>

#include <algorithm>
#include <mutex>

namespace audio {
using namespace core;

constexpr usize NUM_CHANNELS = 2;
constexpr usize SAMPLE_RATE = 44100;
constexpr usize BUFFER_FRAMES = 2048;

static_assert(NUM_CHANNELS == 1 || NUM_CHANNELS == 2, "Mono or stereo audio only");

constexpr f32 lin_to_db(f32 lin) {
    return 10.f * std::log10(lin);
}

constexpr f32 db_to_lin(f32 db) {
    if (db <= -60.f)
        return 0.f;
    return std::pow(10.f, db / 10.f);
}

class Stream {
  public:
    virtual usize read(f32 *data, usize count, usize out_channels) noexcept = 0;

    virtual ~Stream() {}
};

class Channel {
  private:
    std::mutex m_mutex;
    Shared<Stream> m_stream = nullptr;

  public:
    Channel() noexcept;

    Channel(Shared<Stream> stream) noexcept;

    void stop() noexcept;
    void replace(Unique<Stream> &&new_stream) noexcept;
    Shared<Stream> get_stream() noexcept;
};

namespace util {
struct Oscillator {
    const f32 m_off;
    const f32 m_max;
    const f32 m_amp;
    f32 m_phase;

    Oscillator(f32 freq, f32 phase, f32 amp) noexcept;

    virtual f32 next() noexcept = 0;
};

struct SineOscillator : Oscillator {
    using Oscillator::Oscillator;
    f32 next() noexcept;
};

struct SawtoothOscillator : Oscillator {
    using Oscillator::Oscillator;
    f32 next() noexcept;
};

struct SquareOscillator : Oscillator {
    using Oscillator::Oscillator;
    f32 next() noexcept;
};

struct TriangleOscillator : Oscillator {
    using Oscillator::Oscillator;
    f32 next() noexcept;
};
}; // namespace util

namespace generators {
template <typename Osc>
    requires std::is_base_of_v<util::Oscillator, Osc>
class Wave : public Stream {
  private:
    std::mutex m_mutex;
    Osc m_oscillator;

  public:
    Wave(f32 freq, f32 phase, f32 amp) noexcept : m_oscillator(Osc(freq, phase, amp)) {}

    usize read(f32 *samples, usize count, usize out_channels) noexcept {
        std::lock_guard _guard(m_mutex);
        for (usize i = 0; i < count; i++) {
            f32 m = m_oscillator.next();
            std::fill(samples + out_channels * i, samples + out_channels * i + out_channels, m);
        }
        return count;
    }
};

using SineWave = Wave<util::SineOscillator>;
using SawtoothWave = Wave<util::SawtoothOscillator>;
using SquareWave = Wave<util::SquareOscillator>;
using TriangleWave = Wave<util::TriangleOscillator>;
}; // namespace generators

namespace playback {
struct PlaybackData {
    Vector<f32> samples;
    usize in_channels;
};

class Playback : public Stream {
  private:
    std::mutex m_mutex;
    Vector<f32> m_data;
    usize m_head;

    explicit Playback(Vector<f32> &&data);

  public:
    usize read(f32 *buffer, usize count, usize out_channels) noexcept;

    static Shared<Playback> from(const PlaybackData &data) noexcept;
};
}; // namespace playback

namespace effects {
class Mixer : public Stream {
  private:
    std::mutex m_mutex;
    Vector<Shared<Channel>> m_channels;
    Vector<f32> m_buffer;

  public:
    Shared<Channel> add(Shared<Stream> source) noexcept;
    usize read(f32 *buffer, usize count, usize out_channels) noexcept;
};

class Pause : public Stream {
  private:
    std::mutex m_mutex;
    Shared<Stream> m_source;

    bool m_paused;
    f32 m_gain;

  public:
    Pause(Shared<Stream> source, bool paused);

    usize read(f32 *buffer, usize count, usize out_channels) noexcept;

    void toggle();
    void set_paused(bool paused);
    bool is_paused();

    static Shared<Pause> of(Shared<Stream> source, bool paused);
};

class Volume : public Stream {
  private:
    mutable std::mutex m_mutex;
    Shared<Stream> m_source;

    f32 m_gain;
    f32 m_goal_gain;

  public:
    Volume(Shared<Stream> source, f32 gain_db);

    usize read(f32 *buffer, usize count, usize out_channels) noexcept;
    void set_gain(f32 gain_db);
    f32 get_gain() const;

    static Shared<Volume> of(Shared<Stream> source, f32 gain_db);
};

class Pan : public Stream {
  private:
    std::mutex m_mutex;
    Shared<Stream> m_source;

    f32 m_pan;
    f32 m_goal_pan;

  public:
    Pan(Shared<Stream> source, f32 pan);

    usize read(f32 *buffer, usize count, usize out_channels) noexcept;
    void set_pan(f32 volume) noexcept;
    f32 get_pan() noexcept;

    static Shared<Pan> of(Shared<Stream> source, f32 pan);
};

class Compressor : public Stream {
  private:
    std::mutex m_mutex;
    Shared<Stream> m_source;

    f32 m_threshold;
    f32 m_goal_threshold;
    f32 m_ratio;
    f32 m_goal_ratio;
    f32 m_knee;
    f32 m_goal_knee;

  public:
    Compressor(Shared<Stream> source, f32 threshold_db, f32 ratio, f32 knee_db);

    usize read(f32 *buffer, usize count, usize out_channels) noexcept;

    void set_threshold(f32 threshold_db) noexcept;
    void set_ratio(f32 ratio) noexcept;
    void set_knee(f32 knee_db) noexcept;
    f32 get_threshold() noexcept;
    f32 get_ratio() noexcept;
    f32 get_knee() noexcept;

    static Shared<Compressor> of(Shared<Stream> source, f32 threshold_db, f32 ratio, f32 knee_db);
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
