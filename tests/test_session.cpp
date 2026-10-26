#include "../backend/network/Session.h"
#include "../backend/network/TCPServer.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>
#include <cstdint>
#include <string>
#include <thread>
#include <utility>

using systemstar::Session;
using systemstar::SessionBufferStatus;
using systemstar::Socket;
using systemstar::SocketStatus;
using systemstar::TCPServer;

int main() {
    TCPServer server;

    assert(server.start("127.0.0.1", 0, 16));

    const std::uint16_t port = server.localPort();
    assert(port != 0);

    std::thread clientThread([](std::uint16_t clientPort) {
        Socket client;
        assert(client.create());
        if (!client.connect("127.0.0.1", clientPort)) {
            client.close();
            return;
        }

        const std::string firstFragment = "session-";
        const auto firstSend = client.send(
            reinterpret_cast<const std::uint8_t*>(firstFragment.data()),
            firstFragment.size()
        );
        assert(firstSend.status == SocketStatus::Success);
        assert(firstSend.bytes == firstFragment.size());

        std::uint8_t controlBuffer[16]{};
        const auto controlReceive = client.receive(controlBuffer, sizeof(controlBuffer));
        assert(controlReceive.status == SocketStatus::Success);
        assert(std::string(reinterpret_cast<const char*>(controlBuffer), controlReceive.bytes) == "CONT");

        const std::string secondFragment = "test";
        const auto secondSend = client.send(
            reinterpret_cast<const std::uint8_t*>(secondFragment.data()),
            secondFragment.size()
        );
        assert(secondSend.status == SocketStatus::Success);
        assert(secondSend.bytes == secondFragment.size());

        std::uint8_t responseBuffer[64]{};
        const auto receiveResult = client.receive(responseBuffer, sizeof(responseBuffer));
        assert(receiveResult.status == SocketStatus::Success);
        assert(std::string(reinterpret_cast<const char*>(responseBuffer), receiveResult.bytes) == "ACK");
        client.close();
    }, port);

    Socket accepted = server.accept();
    assert(accepted.valid());

    Session session(std::move(accepted), 32);
    assert(session.valid());
    assert(session.maxBufferedBytes() == 32);

    // First TCP fragment is buffered and retained until explicitly consumed.
    const auto firstReceive = session.receiveBuffered();
    assert(firstReceive.status == SessionBufferStatus::Success);
    assert(firstReceive.bytes == 8);
    assert(session.pendingSize() == 8);
    assert(std::string(session.pendingBytes().begin(), session.pendingBytes().end()) == "session-");

    const std::string continueMessage = "CONT";
    const auto continueResult = session.send(
        reinterpret_cast<const std::uint8_t*>(continueMessage.data()),
        continueMessage.size()
    );
    assert(continueResult.status == SocketStatus::Success);
    assert(continueResult.bytes == continueMessage.size());

    // Second fragment appends to the first rather than replacing it.
    const auto secondReceive = session.receiveBuffered();
    assert(secondReceive.status == SessionBufferStatus::Success);
    assert(secondReceive.bytes == 4);
    assert(std::string(session.pendingBytes().begin(), session.pendingBytes().end()) == "session-test");

    // Partial consumption preserves the remaining bytes and their order.
    assert(session.consumePending(8));
    assert(std::string(session.pendingBytes().begin(), session.pendingBytes().end()) == "test");
    assert(!session.consumePending(5));
    assert(std::string(session.pendingBytes().begin(), session.pendingBytes().end()) == "test");
    assert(session.consumePending(4));
    assert(session.pendingSize() == 0);

    const std::string response = "ACK";
    const auto sendResult = session.send(
        reinterpret_cast<const std::uint8_t*>(response.data()),
        response.size()
    );
    assert(sendResult.status == SocketStatus::Success);
    assert(sendResult.bytes == response.size());

    clientThread.join();
    session.close();
    server.stop();
    assert(!session.valid());
    assert(!server.running());
    return 0;
}
