#pragma once

#include "Core/Browser.hpp"

#include <string>

namespace CodeBrowser::Cdp
{
    struct CdpRequest
    {
        int Id = 0;
        std::string Method;
        std::string ParamsJson;
        std::string SessionId;
    };

    class CdpRouter
    {
    public:
        explicit CdpRouter(const Core::Browser& browser);
        [[nodiscard]] std::string Route(const CdpRequest& request) const;

    private:
        const Core::Browser& _browser;
    };
}
