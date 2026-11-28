/*
 *  audio/mixer.cxx
 *
 *  mixer effect implementation
 */

#include "audio/audio.hxx"

namespace audio::effects {
Shared<Channel> Mixer::add(Shared<Stream> source) noexcept {
    std::lock_guard _guard(m_mutex);
    Shared<Channel> channel = Shared<Channel>::create(source);
    m_channels.push_back(channel);
    return channel;
}

usize Mixer::read(float *buffer, usize count) noexcept {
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
} // namespace audio::effects
