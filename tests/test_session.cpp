#include "../backend/network/Session.h"
#include "../backend/network/TCPServer.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>
#include <cstdint>
#include <fcntl.h>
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

        // Enviar el primer fragmento TCP.
        const std::string firstFragment = "session-";

        const auto firstSend = client.send(
            reinterpret_cast<const std::uint8_t*>(firstFragment.data()),
            firstFragment.size()
        );

        assert(firstSend.status == SocketStatus::Success);
        assert(firstSend.bytes == firstFragment.size());

        // Esperar la señal del servidor antes del segundo fragmento.
        std::uint8_t controlBuffer[16]{};

        const auto controlReceive = client.receive(
            controlBuffer,
            sizeof(controlBuffer)
        );

        assert(controlReceive.status == SocketStatus::Success);
        assert(
            std::string(
                reinterpret_cast<const char*>(controlBuffer),
                controlReceive.bytes
            ) == "CONT"
        );

        // Enviar el segundo fragmento TCP.
        const std::string secondFragment = "test";

        const auto secondSend = client.send(
            reinterpret_cast<const std::uint8_t*>(secondFragment.data()),
            secondFragment.size()
        );

        assert(secondSend.status == SocketStatus::Success);
        assert(secondSend.bytes == secondFragment.size());

        // Esperar el ACK final del servidor.
        std::uint8_t responseBuffer[64]{};

        const auto receiveResult = client.receive(
            responseBuffer,
            sizeof(responseBuffer)
        );

        assert(receiveResult.status == SocketStatus::Success);
        assert(
            std::string(
                reinterpret_cast<const char*>(responseBuffer),
                receiveResult.bytes
            ) == "ACK"
        );

        client.close();
    }, port);

    Socket accepted = server.accept();
    assert(accepted.valid());

    // Guardar el descriptor antes de mover el socket a Session.
    const int sessionSocketFd = accepted.nativeHandle();

    // Capacidad de 12 bytes para llenar el búfer exactamente.
    Session session(std::move(accepted), 12);

    assert(session.valid());
    assert(session.maxBufferedBytes() == 12);

    // Recibir el primer fragmento: "session-".
    const auto firstReceive = session.receiveBuffered();

    assert(firstReceive.status == SessionBufferStatus::Success);
    assert(firstReceive.bytes == 8);
    assert(session.pendingSize() == 8);

    assert(
        std::string(
            session.pendingBytes().begin(),
            session.pendingBytes().end()
        ) == "session-"
    );

    // Avisar al cliente que puede enviar el segundo fragmento.
    const std::string continueMessage = "CONT";

    const auto continueResult = session.send(
        reinterpret_cast<const std::uint8_t*>(continueMessage.data()),
        continueMessage.size()
    );

    assert(continueResult.status == SocketStatus::Success);
    assert(continueResult.bytes == continueMessage.size());

    // Recibir "test": el búfer ahora contiene 12 bytes.
    const auto secondReceive = session.receiveBuffered();

    assert(secondReceive.status == SessionBufferStatus::Success);
    assert(secondReceive.bytes == 4);
    assert(session.pendingSize() == 12);

    assert(
        std::string(
            session.pendingBytes().begin(),
            session.pendingBytes().end()
        ) == "session-test"
    );

    // Un búfer lleno no debe aceptar otra lectura.
    const auto fullReceive = session.receiveBuffered();

    assert(fullReceive.status == SessionBufferStatus::BufferFull);
    assert(fullReceive.bytes == 0);
    assert(session.pendingSize() == 12);

    assert(
        std::string(
            session.pendingBytes().begin(),
            session.pendingBytes().end()
        ) == "session-test"
    );

    // Consumir parcialmente conserva el orden de los bytes restantes.
    assert(session.consumePending(8));
    assert(session.pendingSize() == 4);

    assert(
        std::string(
            session.pendingBytes().begin(),
            session.pendingBytes().end()
        ) == "test"
    );

    // No se puede consumir más bytes de los disponibles.
    assert(!session.consumePending(5));
    assert(session.pendingSize() == 4);

    // Consumir los cuatro bytes restantes.
    assert(session.consumePending(4));
    assert(session.pendingSize() == 0);

    // Poner el socket en modo no bloqueante para probar WouldBlock.
    const int socketFlags = ::fcntl(sessionSocketFd, F_GETFL, 0);

    assert(socketFlags >= 0);
    assert(
        ::fcntl(
            sessionSocketFd,
            F_SETFL,
            socketFlags | O_NONBLOCK
        ) == 0
    );

    // Como no hay datos nuevos, la lectura no debe bloquearse.
    const auto wouldBlockReceive = session.receiveBuffered();

    assert(wouldBlockReceive.status == SessionBufferStatus::WouldBlock);
    assert(wouldBlockReceive.bytes == 0);
    assert(session.pendingSize() == 0);

    // Enviar ACK final.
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
