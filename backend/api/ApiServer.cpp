#include "ApiServer.h"

#include <nlohmann/json.hpp>

#include <chrono>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace systemstar {

namespace {

using Json = nlohmann::json;

std::int64_t nowMilliseconds()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

void sendJson(httplib::Response& response, int status, const Json& body)
{
    response.status = status;
    response.set_content(body.dump(), "application/json");
}

bool readNumber(const Json& body, const char* name, double& value)
{
    const auto item = body.find(name);
    if (item == body.end() || !item->is_number()) {
        return false;
    }

    value = item->get<double>();
    return std::isfinite(value);
}

bool readOptionalNumber(
    const Json& body,
    const char* name,
    std::optional<double>& value
)
{
    const auto item = body.find(name);
    if (item == body.end() || item->is_null()) {
        value.reset();
        return true;
    }
    if (!item->is_number()) {
        return false;
    }

    const double parsed = item->get<double>();
    if (!std::isfinite(parsed)) {
        return false;
    }
    value = parsed;
    return true;
}

bool readTimestamp(const Json& body, std::int64_t& timestamp)
{
    const auto item = body.find("recordedAtMs");
    if (item == body.end() || !item->is_number_integer()) {
        return false;
    }

    const long double value = item->get<long double>();
    if (!std::isfinite(value) ||
        value < 1 ||
        value > static_cast<long double>(std::numeric_limits<std::int64_t>::max())) {
        return false;
    }

    timestamp = static_cast<std::int64_t>(value);
    return true;
}

} // namespace

ApiServer::ApiServer(
    PositionRepository& positions,
    std::string mobileWriteToken,
    std::string dashboardReadToken,
    std::string allowedWebOrigin
)
    : positions_(positions),
      mobileWriteToken_(std::move(mobileWriteToken)),
      dashboardReadToken_(std::move(dashboardReadToken)),
      allowedWebOrigin_(std::move(allowedWebOrigin))
{
    if (mobileWriteToken_.empty() || dashboardReadToken_.empty()) {
        throw std::invalid_argument("Los tokens de la API no pueden estar vacíos.");
    }

    server_.set_payload_max_length(16 * 1024);

    server_.Get("/health", [](const httplib::Request&, httplib::Response& response) {
        sendJson(response, 200, {{"status", "ok"}});
    });

    server_.Options(R"(/api/v1/.*)", [this](
        const httplib::Request& request,
        httplib::Response& response
    ) {
        if (!isAllowedOrigin(request)) {
            sendJson(response, 403, {{"error", "origin_not_allowed"}});
            return;
        }

        addCorsHeaders(request, response);
        response.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        response.set_header("Access-Control-Allow-Headers", "Authorization, Content-Type");
        response.status = 204;
    });

    server_.Post("/api/v1/mobile/positions", [this](
        const httplib::Request& request,
        httplib::Response& response
    ) {
        if (!isAllowedOrigin(request)) {
            sendJson(response, 403, {{"error", "origin_not_allowed"}});
            return;
        }
        addCorsHeaders(request, response);

        if (!isAuthorized(request, mobileWriteToken_)) {
            response.set_header("WWW-Authenticate", "Bearer");
            response.set_header("Cache-Control", "no-store");
            sendJson(response, 401, {{"error", "unauthorized"}});
            return;
        }
        response.set_header("Cache-Control", "no-store");

        const Json body = Json::parse(request.body, nullptr, false);
        if (body.is_discarded() || !body.is_object()) {
            sendJson(response, 400, {{"error", "invalid_json"}});
            return;
        }

        const auto device = body.find("deviceId");
        if (device == body.end() || !device->is_string()) {
            sendJson(response, 400, {{"error", "invalid_device_id"}});
            return;
        }

        const std::string deviceId = device->get<std::string>();
        if (deviceId.empty() || deviceId.size() > 128) {
            sendJson(response, 400, {{"error", "invalid_device_id"}});
            return;
        }

        MobilePosition position{
            deviceId,
            0.0,
            0.0,
            0.0,
            0,
            std::nullopt,
            std::nullopt,
            nowMilliseconds(),
        };

        if (!readNumber(body, "latitude", position.latitude) ||
            position.latitude < -90.0 || position.latitude > 90.0 ||
            !readNumber(body, "longitude", position.longitude) ||
            position.longitude < -180.0 || position.longitude > 180.0 ||
            !readNumber(body, "accuracyMeters", position.accuracyMeters) ||
            position.accuracyMeters < 0.0 || position.accuracyMeters > 10000.0 ||
            !readTimestamp(body, position.recordedAtMs) ||
            !readOptionalNumber(body, "speedMetersPerSecond", position.speedMetersPerSecond) ||
            !readOptionalNumber(body, "headingDegrees", position.headingDegrees)) {
            sendJson(response, 400, {{"error", "invalid_position"}});
            return;
        }

        if ((position.speedMetersPerSecond &&
             (*position.speedMetersPerSecond < 0.0 ||
              *position.speedMetersPerSecond > 500.0)) ||
            (position.headingDegrees &&
             (*position.headingDegrees < 0.0 ||
              *position.headingDegrees > 360.0))) {
            sendJson(response, 400, {{"error", "invalid_motion_data"}});
            return;
        }

        const std::int64_t currentTime = nowMilliseconds();
        if (position.recordedAtMs > currentTime + 5 * 60 * 1000) {
            sendJson(response, 400, {{"error", "timestamp_in_future"}});
            return;
        }
        position.receivedAtMs = currentTime;

        try {
            if (!positions_.saveMobilePosition(position)) {
                sendJson(response, 409, {{"error", "stale_position"}});
                return;
            }
        } catch (const std::exception& error) {
            std::cerr << "No se pudo guardar una posición móvil: "
                      << error.what() << '\n';
            sendJson(response, 500, {{"error", "storage_error"}});
            return;
        }

        sendJson(response, 201, {
            {"status", "stored"},
            {"deviceId", position.deviceId},
            {"receivedAtMs", position.receivedAtMs},
        });
    });

    server_.Get("/api/v1/positions/latest", [this](
        const httplib::Request& request,
        httplib::Response& response
    ) {
        if (!isAllowedOrigin(request)) {
            sendJson(response, 403, {{"error", "origin_not_allowed"}});
            return;
        }
        addCorsHeaders(request, response);

        if (!isAuthorized(request, dashboardReadToken_)) {
            response.set_header("WWW-Authenticate", "Bearer");
            response.set_header("Cache-Control", "no-store");
            sendJson(response, 401, {{"error", "unauthorized"}});
            return;
        }
        response.set_header("Cache-Control", "no-store");

        try {
            Json result = Json::array();
            for (const auto& position : positions_.latestMobilePositions()) {
                Json record{
                    {"deviceId", position.deviceId},
                    {"latitude", position.latitude},
                    {"longitude", position.longitude},
                    {"accuracyMeters", position.accuracyMeters},
                    {"recordedAtMs", position.recordedAtMs},
                    {"receivedAtMs", position.receivedAtMs},
                };
                record["speedMetersPerSecond"] = position.speedMetersPerSecond
                    ? Json(*position.speedMetersPerSecond)
                    : Json(nullptr);
                record["headingDegrees"] = position.headingDegrees
                    ? Json(*position.headingDegrees)
                    : Json(nullptr);
                result.push_back(std::move(record));
            }
            sendJson(response, 200, result);
        } catch (const std::exception& error) {
            std::cerr << "No se pudieron leer posiciones móviles: "
                      << error.what() << '\n';
            sendJson(response, 500, {{"error", "storage_error"}});
        }
    });
}

bool ApiServer::bind(const std::string& address, std::uint16_t port)
{
    return server_.bind_to_port(address, port);
}

bool ApiServer::listenAfterBind()
{
    return server_.listen_after_bind();
}

void ApiServer::stop()
{
    server_.stop();
}

bool ApiServer::isAuthorized(
    const httplib::Request& request,
    const std::string& expectedToken
) const
{
    constexpr std::string_view prefix = "Bearer ";
    const std::string authorization = request.get_header_value("Authorization");
    if (!authorization.starts_with(prefix)) {
        return false;
    }

    const std::string_view supplied(authorization.data() + prefix.size(),
                                    authorization.size() - prefix.size());
    if (supplied.size() != expectedToken.size()) {
        return false;
    }

    unsigned char difference = 0;
    for (std::size_t index = 0; index < supplied.size(); ++index) {
        difference |= static_cast<unsigned char>(
            supplied[index] ^ expectedToken[index]);
    }
    return difference == 0;
}

bool ApiServer::isAllowedOrigin(const httplib::Request& request) const
{
    const std::string origin = request.get_header_value("Origin");
    return origin.empty() || origin == allowedWebOrigin_;
}

void ApiServer::addCorsHeaders(
    const httplib::Request& request,
    httplib::Response& response
) const
{
    const std::string origin = request.get_header_value("Origin");
    if (!origin.empty() && origin == allowedWebOrigin_) {
        response.set_header("Access-Control-Allow-Origin", allowedWebOrigin_);
        response.set_header("Vary", "Origin");
    }
}

} // namespace systemstar