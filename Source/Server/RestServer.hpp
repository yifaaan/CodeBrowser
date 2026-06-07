#pragma once

#include <cstdint>
#include <string>

namespace CodeBrowser::Server
{
    class RestServer
    {
    public:
        RestServer(std::string host, std::uint16_t port, bool dev);
        [[nodiscard]] std::string Health() const;
        int Run() const;

    private:
        std::string _host;
        std::uint16_t _port;
        bool _dev;
    };
}
