/*
 *  audio/audio.cxx
 *
 *  primary audio lib source
 */

#include "audio/audio.hxx"

#include <algorithm>
#include <sokol_audio.h>
#include <sokol_log.h>

using namespace core;

namespace audio {
class _AudioOutput {
  private:
    std::mutex m_mutex;
    Shared<Channel> m_channel;
    Vector<f32> m_last;

  public:
    _AudioOutput() : m_channel(Shared<Channel>::create()) {}

    void output(f32 *buffer, i32 count, i32 out_channels) {
        std::lock_guard _guard(m_mutex);
        usize frames = 0;
        if (m_channel) {
            auto stream = m_channel->get_stream();
            if (stream) {
                frames = stream->read(buffer, count, out_channels);
                if (frames == 0)
                    m_channel->stop();
            }
        }
        std::fill(buffer + frames * out_channels, buffer + count * out_channels, 0);
        m_last.resize(count * out_channels);
        std::copy(buffer, buffer + count * out_channels, m_last.data());
    }

    void set_channel(Shared<Channel> channel) {
        std::lock_guard _guard(m_mutex);
        m_channel = channel;
    }

    Vector<f32> get_output() {
        std::lock_guard _guard(m_mutex);
        return m_last;
    }
};

struct _AudioState {
    bool initialized = false;
    Unique<_AudioOutput> output = nullptr;
};

static _AudioState _audio_state;

static void stream_cb(f32 *buffer, i32 count, i32 out_channels) {
    _audio_state.output->output(buffer, count, out_channels);
}

Result<void> init() {
    if (_audio_state.initialized)
        return Err(InitError::already_initialized);

    _audio_state.output = Unique<_AudioOutput>::create();

    saudio_desc audio_desc{};
    audio_desc.num_channels = NUM_CHANNELS;
    audio_desc.sample_rate = SAMPLE_RATE;
    audio_desc.buffer_frames = BUFFER_FRAMES;
    audio_desc.logger.func = slog_func;
    audio_desc.stream_cb = stream_cb;
    saudio_setup(&audio_desc);

    if (!saudio_isvalid())
        return Err(InitError::audio_failed);

    _audio_state.initialized = true;

    return {};
}

Result<void> cleanup() {
    if (!_audio_state.initialized)
        return Err(CleanupError::not_initialized);

    saudio_shutdown();
    _audio_state.initialized = false;
    _audio_state.output.reset();

    return {};
}

void set_output(Shared<Channel> channel) {
    if (!_audio_state.initialized)
        return;
    if (!_audio_state.output)
        return;

    _audio_state.output->set_channel(std::move(channel));
};

Vector<f32> get_output() {
    return _audio_state.output->get_output();
}
} // namespace audio
