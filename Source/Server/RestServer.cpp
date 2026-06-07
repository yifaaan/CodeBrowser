#include "Server/RestServer.hpp"

#include <iostream>
#include <nlohmann/json.hpp>
#include <utility>

namespace CodeBrowser::Server
{
    RestServer::RestServer(std::string host, std::uint16_t port, bool dev)
        : _host(std::move(host))
        , _port(port)
        , _dev(dev)
    {
    }

    std::string RestServer::Health() const
    {
        return nlohmann::json{{"status", "ok"}, {"version", "0.1.0"}, {"dev", _dev}}.dump(2);
    }

    int RestServer::Run() const
    {
        std::cout << "REST server skeleton listening at " << _host << ':' << _port << '\n';
        return 0;
    }
}
