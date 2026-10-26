#pragma once

#include "PacketBuffer.h"
#include "Socket.h"
#include <vector>
#include <cstddef>
#include <cstdint>

namespace systemstar {

enum class SessionBufferStatus {
    Success,
    Closed,
    WouldBlock,
    BufferFull,
    Error
};

struct SessionBufferResult {
    SessionBufferStatus status;
    std::size_t bytes;
};

class Session {
public:
    static constexpr std::size_t DefaultMaxBufferedBytes = 64 * 1024;

    explicit Session(
        Socket socket,
        std::size_t maxBufferedBytes = DefaultMaxBufferedBytes
    );
    ~Session();

    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    Session(Session&& other) noexcept;
    Session& operator=(Session&& other) noexcept;

    // Direct socket receive, retained for callers that manage their own framing.
    SocketResult receive(
        std::uint8_t* buffer,
        std::size_t size
    );

    // Receive bytes into this session's bounded, persistent buffer.
    SessionBufferResult receiveBuffered(std::size_t maxReadSize = 4096);

    const std::vector<std::uint8_t>& pendingBytes() const noexcept;
    std::size_t pendingSize() const noexcept;
    std::size_t maxBufferedBytes() const noexcept;
    bool consumePending(std::size_t size);

    SocketResult send(
        const std::uint8_t* data,
        std::size_t size
    );

    bool valid() const noexcept;

    void close() noexcept;

private:
    Socket socket_;
    PacketBuffer packetBuffer_;
};

} // namespace systemstar
