/**
 * inicio de @systemStar operador central de @BlueStarcompany
 *
 **/
#include "api/ApiServer.h"
#include "network/TCPServer.h"
#include "repositories/PositionRepository.h"
#include "utils/Config.h"

#include <charconv>
#include <atomic>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <iostream>
#include <memory>
#include <pthread.h>
#include <string>
#include <string_view>
#include <thread>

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
        << " [--config ARCHIVO] [--bind DIRECCION] [--port PUERTO]"
        << " [--http-bind DIRECCION] [--http-port PUERTO]\n"
        << "Por defecto: config/systemstar.conf.example, "
        << "TCP en 127.0.0.1 y HTTP en 127.0.0.1.\n"
        << "La API móvil requiere SYSTEMSTAR_MOBILE_TOKEN.\n";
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
    std::string bindAddress;
    std::string httpBindAddress;
    bool bindAddressOverridden = false;
    bool httpBindAddressOverridden = false;
    std::uint16_t portOverride = 0;
    std::uint16_t httpPortOverride = 0;

    for (int i = 1; i < argc; ++i) {
        const std::string_view argument(argv[i]);

        if (argument == "--help" || argument == "-h") {
            printUsage(argv[0]);
            return 0;
        }

        if (argument == "--config" ||
            argument == "--bind" ||
            argument == "--port" ||
            argument == "--http-bind" ||
            argument == "--http-port") {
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
                bindAddressOverridden = true;
            } else if (argument == "--http-bind") {
                httpBindAddress = value;
                httpBindAddressOverridden = true;
            } else if (!parsePort(
                           value,
                           argument == "--http-port"
                               ? httpPortOverride
                               : portOverride)) {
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

    if (!bindAddressOverridden) {
        bindAddress = config.getBindAddress();
    }
    if (!httpBindAddressOverridden) {
        httpBindAddress = config.getHttpBindAddress();
    }

    const char* tokenEnvironment = std::getenv("SYSTEMSTAR_MOBILE_TOKEN");
    if (!tokenEnvironment || std::string_view(tokenEnvironment).size() < 32) {
        std::cerr << "Define SYSTEMSTAR_MOBILE_TOKEN con al menos 32 caracteres "
                     "aleatorios antes de iniciar.\n";
        return 1;
    }
    const char* dashboardTokenEnvironment =
        std::getenv("SYSTEMSTAR_DASHBOARD_TOKEN");
    if (!dashboardTokenEnvironment ||
        std::string_view(dashboardTokenEnvironment).size() < 32) {
        std::cerr << "Define SYSTEMSTAR_DASHBOARD_TOKEN con al menos 32 caracteres "
                     "aleatorios antes de iniciar.\n";
        return 1;
    }
    if (std::string_view(tokenEnvironment) ==
        std::string_view(dashboardTokenEnvironment)) {
        std::cerr << "SYSTEMSTAR_MOBILE_TOKEN y SYSTEMSTAR_DASHBOARD_TOKEN "
                     "deben ser diferentes.\n";
        return 1;
    }

    const char* webOriginEnvironment = std::getenv("SYSTEMSTAR_WEB_ORIGIN");
    const std::string webOrigin = webOriginEnvironment
        ? webOriginEnvironment
        : "http://localhost:5173";

    const auto port = portOverride != 0
        ? portOverride
        : static_cast<std::uint16_t>(config.getServerPort());
    const auto httpPort = httpPortOverride != 0
        ? httpPortOverride
        : static_cast<std::uint16_t>(config.getHttpPort());

    std::unique_ptr<systemstar::PositionRepository> positions;
    try {
        positions = std::make_unique<systemstar::PositionRepository>(
            config.getDatabasePath());
    } catch (const std::exception& error) {
        std::cerr << "No se pudo iniciar el almacenamiento de posiciones: "
                  << error.what() << '\n';
        return 1;
    }

    systemstar::ApiServer api(
        *positions,
        tokenEnvironment,
        dashboardTokenEnvironment,
        webOrigin);

    if (!api.bind(httpBindAddress, httpPort)) {
        std::cerr << "No se pudo iniciar la API HTTP en "
                  << httpBindAddress << ':' << httpPort
                  << ". Verifica la dirección y que el puerto esté libre.\n";
        return 1;
    }

    systemstar::TCPServer server;
    if (!server.start(bindAddress, port, 16)) {
        std::cerr << "No se pudo iniciar el listener TCP en "
                  << bindAddress << ':' << port
                  << ". Verifica la dirección y que el puerto esté libre.\n";
        return 1;
    }

    sigset_t workerSignals;
    sigemptyset(&workerSignals);
    sigaddset(&workerSignals, SIGINT);
    sigaddset(&workerSignals, SIGTERM);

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

    std::atomic<bool> shuttingDown{false};
    std::thread apiThread([&] {
        const int signalMaskResult =
            pthread_sigmask(SIG_BLOCK, &workerSignals, nullptr);
        if (signalMaskResult != 0) {
            std::cerr << "No se pudieron bloquear señales en el hilo HTTP: "
                      << std::strerror(signalMaskResult) << '\n';
        }
        if (!api.listenAfterBind() && !shuttingDown.load()) {
            std::cerr << "La API HTTP dejó de escuchar inesperadamente.\n";
        }
    });

    std::cout << "systemStar escuchando en "
              << bindAddress << ':' << port
              << " (TCP) y " << httpBindAddress << ':' << httpPort
              << " (HTTP). Ctrl+C para detener.\n"
              << "API móvil: POST /api/v1/mobile/positions; "
              << "consulta: GET /api/v1/positions/latest.\n";

    int exitCode = 0;
    while (serverRunning) {
        systemstar::Socket client = server.accept();
        if (!client.valid()) {
            if (serverRunning) {
                std::cerr << "Falló la aceptación de una conexión TCP.\n";
                exitCode = 1;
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
    shuttingDown.store(true);
    api.stop();
    apiThread.join();
    std::cout << "systemStar detenido.\n";
    return exitCode;
}
