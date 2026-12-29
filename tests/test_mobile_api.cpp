#include "../backend/api/ApiServer.h"
#include "../backend/repositories/PositionRepository.h"

#include <arpa/inet.h>
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <sys/socket.h>
#include <unistd.h>

#include <cassert>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <string>
#include <thread>

namespace {

std::uint16_t findAvailablePort()
{
    const int socketHandle = ::socket(AF_INET, SOCK_STREAM, 0);
    assert(socketHandle >= 0);

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = 0;
    assert(::bind(
        socketHandle,
        reinterpret_cast<const sockaddr*>(&address),
        sizeof(address)) == 0);

    socklen_t addressLength = sizeof(address);
    assert(::getsockname(
        socketHandle,
        reinterpret_cast<sockaddr*>(&address),
        &addressLength) == 0);
    const auto port = ntohs(address.sin_port);
    ::close(socketHandle);
    return port;
}

} // namespace

int main()
{
    const auto databasePath =
        std::filesystem::temp_directory_path() /
        ("systemstar-mobile-api-" + std::to_string(::getpid()) + ".sqlite3");
    const auto port = findAvailablePort();
    const std::string mobileToken(48, 't');
    const std::string dashboardToken(48, 'd');
    const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    {
        systemstar::PositionRepository positions(databasePath.string());
        systemstar::ApiServer api(
            positions,
            mobileToken,
            dashboardToken,
            "http://localhost:5173");
        assert(api.bind("127.0.0.1", port));

        std::thread serverThread([&api] {
            api.listenAfterBind();
        });

        httplib::Client client("127.0.0.1", port);
        client.set_connection_timeout(1, 0);
        client.set_read_timeout(1, 0);

        httplib::Result health;
        for (int attempt = 0; attempt < 50; ++attempt) {
            health = client.Get("/health");
            if (health) {
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        assert(health);
        assert(health->status == 200);

        const auto unauthorized = client.Get(
            "/api/v1/positions/latest",
            httplib::Headers{{"Authorization", "Bearer " + mobileToken}});
        assert(unauthorized);
        assert(unauthorized->status == 401);

        const auto invalidPosition = nlohmann::json{
            {"deviceId", "android-test"},
            {"latitude", 91.0},
            {"longitude", -99.1},
            {"accuracyMeters", 8.0},
            {"recordedAtMs", now},
        }.dump();
        httplib::Headers authorization{
            {"Authorization", "Bearer " + mobileToken},
            {"Origin", "http://localhost:5173"},
        };
        const auto rejected = client.Post(
            "/api/v1/mobile/positions",
            authorization,
            invalidPosition,
            "application/json");
        assert(rejected);
        assert(rejected->status == 400);

        httplib::Headers untrustedOrigin{
            {"Authorization", "Bearer " + mobileToken},
            {"Origin", "https://not-allowed.example"},
        };
        const auto originRejected = client.Post(
            "/api/v1/mobile/positions",
            untrustedOrigin,
            invalidPosition,
            "application/json");
        assert(originRejected);
        assert(originRejected->status == 403);

        const auto position = nlohmann::json{
            {"deviceId", "android-test"},
            {"latitude", 19.4326},
            {"longitude", -99.1332},
            {"accuracyMeters", 8.0},
            {"recordedAtMs", now},
            {"speedMetersPerSecond", 3.2},
            {"headingDegrees", 120.0},
        }.dump();
        const auto accepted = client.Post(
            "/api/v1/mobile/positions",
            authorization,
            position,
            "application/json");
        assert(accepted);
        assert(accepted->status == 201);
        assert(accepted->get_header_value("Access-Control-Allow-Origin") ==
               "http://localhost:5173");

        auto staleRecord = nlohmann::json::parse(position);
        staleRecord["latitude"] = 20.0;
        staleRecord["recordedAtMs"] = now - 1000;
        const auto stale = client.Post(
            "/api/v1/mobile/positions",
            authorization,
            staleRecord.dump(),
            "application/json");
        assert(stale);
        assert(stale->status == 409);

        const auto latest = client.Get(
            "/api/v1/positions/latest",
            httplib::Headers{{"Authorization", "Bearer " + dashboardToken}});
        assert(latest);
        assert(latest->status == 200);
        const auto records = nlohmann::json::parse(latest->body);
        assert(records.size() == 1);
        assert(records[0]["deviceId"] == "android-test");
        assert(records[0]["latitude"] == 19.4326);

        api.stop();
        serverThread.join();
    }

    {
        systemstar::PositionRepository positions(databasePath.string());
        const auto records = positions.latestMobilePositions();
        assert(records.size() == 1);
        assert(records[0].deviceId == "android-test");
    }

    std::filesystem::remove(databasePath);
    std::filesystem::remove(databasePath.string() + "-wal");
    std::filesystem::remove(databasePath.string() + "-shm");
    return 0;
}
