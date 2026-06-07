#pragma once

#include "Cdp/CdpRouter.hpp"

#include <cstdint>
#include <string>

namespace CodeBrowser::Cdp
{
    class CdpServer
    {
    public:
        CdpServer(const Core::Browser& browser, std::string host, std::uint16_t port);
        [[nodiscard]] std::string VersionResponse() const;
        [[nodiscard]] std::string ListResponse() const;
        int Run() const;

    private:
        const Core::Browser& _browser;
        std::string _host;
        std::uint16_t _port;
        CdpRouter _router;
    };
}
