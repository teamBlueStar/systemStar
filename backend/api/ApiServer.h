#ifndef API_SERVER_H
#define API_SERVER_H

#include "../repositories/PositionRepository.h"

#include <httplib.h>

#include <cstdint>
#include <string>

namespace systemstar {

class ApiServer {
public:
    ApiServer(
        PositionRepository& positions,
        std::string mobileWriteToken,
        std::string dashboardReadToken,
        std::string allowedWebOrigin
    );

    bool bind(const std::string& address, std::uint16_t port);
    bool listenAfterBind();
    void stop();

private:
    bool isAuthorized(
        const httplib::Request& request,
        const std::string& expectedToken
    ) const;
    bool isAllowedOrigin(const httplib::Request& request) const;
    void addCorsHeaders(const httplib::Request& request, httplib::Response& response) const;

    PositionRepository& positions_;
    std::string mobileWriteToken_;
    std::string dashboardReadToken_;
    std::string allowedWebOrigin_;
    httplib::Server server_;
};

} // namespace systemstar

#endif