#include "Session.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace systemstar {

Session::Session(Socket socket, std::size_t maxBufferedBytes)
    : socket_(std::move(socket)),
      packetBuffer_(maxBufferedBytes) {
}

Session::~Session() {
    close();
}

Session::Session(Session&& other) noexcept
    : socket_(std::move(other.socket_)),
      packetBuffer_(std::move(other.packetBuffer_)) {
}

Session& Session::operator=(Session&& other) noexcept {
    if (this != &other) {
        close();

        socket_ = std::move(other.socket_);
        packetBuffer_ = std::move(other.packetBuffer_);
    }

    return *this;
}

SocketResult Session::receive(
    std::uint8_t* buffer,
    std::size_t size
) {
    return socket_.receive(buffer, size);
}

SessionBufferResult Session::receiveBuffered(std::size_t maxReadSize) {
    if (maxReadSize == 0) {
        return {SessionBufferStatus::Error, 0};
    }

    const std::size_t available =
        packetBuffer_.maxSize() - packetBuffer_.size();

    if (available == 0) {
        return {SessionBufferStatus::BufferFull, 0};
    }

    const std::size_t readSize = std::min(maxReadSize, available);
    std::vector<std::uint8_t> readBuffer(readSize);
    const SocketResult result = socket_.receive(readBuffer.data(), readBuffer.size());

    switch (result.status) {
        case SocketStatus::Success:
            if (!packetBuffer_.append(readBuffer.data(), result.bytes)) {
                // The read size is bounded by available capacity, so this is an
                // invariant guard rather than an expected runtime path.
                return {SessionBufferStatus::Error, 0};
            }
            return {SessionBufferStatus::Success, result.bytes};
        case SocketStatus::Closed:
            return {SessionBufferStatus::Closed, 0};
        case SocketStatus::WouldBlock:
            return {SessionBufferStatus::WouldBlock, 0};
        case SocketStatus::Error:
        default:
            return {SessionBufferStatus::Error, 0};
    }
}

const std::vector<std::uint8_t>& Session::pendingBytes() const noexcept {
    return packetBuffer_.bytes();
}

std::size_t Session::pendingSize() const noexcept {
    return packetBuffer_.size();
}

std::size_t Session::maxBufferedBytes() const noexcept {
    return packetBuffer_.maxSize();
}

bool Session::consumePending(std::size_t size) {
    return packetBuffer_.consume(size);
}

SocketResult Session::send(
    const std::uint8_t* data,
    std::size_t size
) {
    return socket_.send(data, size);
}

bool Session::valid() const noexcept {
    return socket_.valid();
}

void Session::close() noexcept {
    socket_.close();
}

} // namespace systemstar
