#include "Cdp/CdpServer.hpp"

#include <iostream>
#include <nlohmann/json.hpp>
#include <utility>

namespace CodeBrowser::Cdp
{
    CdpServer::CdpServer(const Core::Browser& browser, std::string host, std::uint16_t port)
        : _browser(browser)
        , _host(std::move(host))
        , _port(port)
        , _router(_browser)
    {
    }

    std::string CdpServer::VersionResponse() const
    {
        return nlohmann::json{
            {"Browser", "CodeBrowser/" + _browser.GetVersion()},
            {"Protocol-Version", "1.3"},
            {"webSocketDebuggerUrl", "ws://" + _host + ":" + std::to_string(_port) + "/devtools/browser/codebrowser"},
        }.dump(2);
    }

    std::string CdpServer::ListResponse() const
    {
        return nlohmann::json::array().dump(2);
    }

    int CdpServer::Run() const
    {
        std::cout << "CDP server skeleton listening at " << _host << ':' << _port << '\n';
        return 0;
    }
}
