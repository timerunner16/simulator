/*
 *  audio/channel.cxx
 *
 *  channel implementation
 */

#include "audio/audio.hxx"

namespace audio {
Channel::Channel() noexcept : m_stream(nullptr) {}

Channel::Channel(Shared<Stream> stream) noexcept : m_stream(std::move(stream)) {}

void Channel::stop() noexcept {
    std::lock_guard _guard(m_mutex);
    m_stream = nullptr;
}

void Channel::replace(Unique<Stream> &&new_stream) noexcept {
    std::lock_guard _guard(m_mutex);
    m_stream = std::move(new_stream);
}

Shared<Stream> Channel::get_stream() noexcept {
    return m_stream;
}
} // namespace audio
