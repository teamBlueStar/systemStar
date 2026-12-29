/**
 * inicio de @systemStar operador central de @BlueStarcompany
 *
 **/
#include "network/TCPServer.h"
#include "utils/Config.h"

#include <charconv>
#include <csignal>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>

namespace {

volatile std::sig_atomic_t serverRunning = 1;

void handleSignal(int)
{
    serverRunning = 0;
}

void printUsage(const char* executable)
{
    std::cout
        << "Uso: " << executable
        << " [--config ARCHIVO] [--bind DIRECCION] [--port PUERTO]\n"
        << "Por defecto: config/systemstar.conf.example, "
        << "127.0.0.1 y el puerto indicado en la configuración.\n";
}

bool parsePort(std::string_view value, std::uint16_t& port)
{
    unsigned int parsed = 0;
    const auto result = std::from_chars(
        value.data(),
        value.data() + value.size(),
        parsed);

    if (result.ec != std::errc{} ||
        result.ptr != value.data() + value.size() ||
        parsed == 0 ||
        parsed > 65535) {
        return false;
    }

    port = static_cast<std::uint16_t>(parsed);
    return true;
}

} // namespace

int main(int argc, char* argv[])
{
    std::string configPath = "config/systemstar.conf.example";
    std::string bindAddress = "127.0.0.1";
    std::uint16_t portOverride = 0;

    for (int i = 1; i < argc; ++i) {
        const std::string_view argument(argv[i]);

        if (argument == "--help" || argument == "-h") {
            printUsage(argv[0]);
            return 0;
        }

        if (argument == "--config" ||
            argument == "--bind" ||
            argument == "--port") {
            if (i + 1 >= argc) {
                std::cerr << "Falta el valor para " << argument << ".\n";
                printUsage(argv[0]);
                return 2;
            }

            const std::string_view value(argv[++i]);

            if (argument == "--config") {
                configPath = value;
            } else if (argument == "--bind") {
                bindAddress = value;
            } else if (!parsePort(value, portOverride)) {
                std::cerr << "Puerto inválido: " << value
                          << " (debe estar entre 1 y 65535).\n";
                return 2;
            }

            continue;
        }

        std::cerr << "Argumento desconocido: " << argument << '\n';
        printUsage(argv[0]);
        return 2;
    }

    Config config;
    if (!config.load(configPath)) {
        std::cerr << "No se pudo leer la configuración: "
                  << configPath << '\n';
        return 1;
    }

    const auto port = portOverride != 0
        ? portOverride
        : static_cast<std::uint16_t>(config.getServerPort());

    systemstar::TCPServer server;
    if (!server.start(bindAddress, port, 16)) {
        std::cerr << "No se pudo iniciar el listener TCP en "
                  << bindAddress << ':' << port
                  << ". Verifica la dirección y que el puerto esté libre.\n";
        return 1;
    }

    struct sigaction signalAction {};
    signalAction.sa_handler = handleSignal;
    sigemptyset(&signalAction.sa_mask);
    signalAction.sa_flags = 0;
    if (sigaction(SIGINT, &signalAction, nullptr) != 0 ||
        sigaction(SIGTERM, &signalAction, nullptr) != 0) {
        std::cerr << "No se pudieron configurar las señales de cierre.\n";
        server.stop();
        return 1;
    }

    std::cout << "systemStar escuchando en "
              << bindAddress << ':' << port
              << " (Ctrl+C para detener).\n"
              << "Modo TCP básico: recibe bytes, sin decodificar protocolos GPS.\n";

    while (serverRunning) {
        systemstar::Socket client = server.accept();
        if (!client.valid()) {
            if (serverRunning) {
                std::cerr << "Falló la aceptación de una conexión TCP.\n";
                server.stop();
                return 1;
            }
            break;
        }

        std::cout << "Cliente TCP conectado.\n";
        std::uint8_t buffer[4096];
        std::size_t totalBytes = 0;

        while (serverRunning) {
            const systemstar::SocketResult result =
                client.receive(buffer, sizeof(buffer));

            if (result.status == systemstar::SocketStatus::Success) {
                totalBytes += result.bytes;
                continue;
            }

            if (result.status == systemstar::SocketStatus::Error &&
                serverRunning) {
                std::cerr << "Error al recibir datos del cliente TCP.\n";
            }
            break;
        }

        std::cout << "Cliente TCP desconectado; bytes recibidos: "
                  << totalBytes << ".\n";
    }

    server.stop();
    std::cout << "systemStar detenido.\n";
    return 0;
}
