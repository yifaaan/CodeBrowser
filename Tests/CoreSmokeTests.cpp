#include "Cdp/CdpRouter.hpp"
#include "Core/Browser.hpp"
#include "Kg/KnowledgeGraph.hpp"
#include "Server/RestServer.hpp"

#include <cassert>
#include <string>

int main()
{
    const auto browser = CodeBrowser::Core::Browser{};
    const auto result = browser.Navigate("missing-file.html");

    assert(result.Page.Title == "CodeBrowser Placeholder");
    assert(result.Tree.Stats.TotalNodes >= 2);
    assert(browser.Render(result, CodeBrowser::Core::OutputFormat::Markdown, false, false).find("document") != std::string::npos);

    const auto router = CodeBrowser::Cdp::CdpRouter{browser};
    assert(router.Route({.Id = 1, .Method = "Browser.getVersion"}).find("CodeBrowser") != std::string::npos);

    const auto server = CodeBrowser::Server::RestServer{"127.0.0.1", 7788, true};
    assert(server.Health().find("\"status\"") != std::string::npos);

    const auto graph = CodeBrowser::Kg::KnowledgeGraph{browser};
    assert(graph.Crawl("missing-file.html", 1, 1).find("\"visited\"") != std::string::npos);

    return 0;
}
