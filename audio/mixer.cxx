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

usize Mixer::read(f32 *buffer, usize count, usize out_channels) noexcept {
    std::lock_guard _guard(m_mutex);
    m_buffer.resize(count * out_channels);
    std::fill(buffer, buffer + count * out_channels, 0.f);

    for (auto &channel : m_channels) {
        auto stream = channel->get_stream();
        usize read = 0;
        if (stream) {
            read = stream->read(m_buffer.data(), count, out_channels);
            for (usize i = 0; i < read * out_channels; i++)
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
