#include "Cdp/CdpRouter.hpp"

#include <nlohmann/json.hpp>
#include <utility>

namespace
{
    nlohmann::json Success(int id, nlohmann::json result)
    {
        return {{"id", id}, {"result", std::move(result)}};
    }

    nlohmann::json Error(int id, std::string message)
    {
        return {{"id", id}, {"error", {{"code", -32601}, {"message", std::move(message)}}}};
    }
}

namespace CodeBrowser::Cdp
{
    CdpRouter::CdpRouter(const Core::Browser& browser)
        : _browser(browser)
    {
    }

    std::string CdpRouter::Route(const CdpRequest& request) const
    {
        if (request.Method == "Browser.getVersion")
        {
            return Success(request.Id,
                {
                    {"protocolVersion", "1.3"},
                    {"product", "CodeBrowser/" + _browser.GetVersion()},
                    {"revision", "0"},
                    {"userAgent", "CodeBrowser/" + _browser.GetVersion()},
                    {"jsVersion", "0"},
                })
                .dump(2);
        }

        if (request.Method == "Target.getTargets")
        {
            return Success(request.Id, {{"targetInfos", nlohmann::json::array()}}).dump(2);
        }

        if (request.Method == "Page.enable" || request.Method == "DOM.enable" || request.Method == "Network.enable" ||
            request.Method == "Runtime.enable" || request.Method == "Log.enable" || request.Method == "Console.enable" ||
            request.Method == "Open.enable")
        {
            return Success(request.Id, nlohmann::json::object()).dump(2);
        }

        if (request.Method == "Open.semanticTree")
        {
            const auto result = _browser.Navigate("about:blank");
            return Success(request.Id, nlohmann::json::parse(_browser.Render(result, Core::OutputFormat::Json, false, false))).dump(2);
        }

        return Error(request.Id, "Method not found: " + request.Method).dump(2);
    }
}
