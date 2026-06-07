#include "Kg/KnowledgeGraph.hpp"

#include <nlohmann/json.hpp>

namespace CodeBrowser::Kg
{
    KnowledgeGraph::KnowledgeGraph(const Core::Browser& browser)
        : _browser(browser)
    {
    }

    std::string KnowledgeGraph::Crawl(std::string_view rootUrl, std::size_t maxDepth, std::size_t maxPages) const
    {
        const auto result = _browser.Navigate(rootUrl);
        return nlohmann::json{
            {"root", std::string{rootUrl}},
            {"max_depth", maxDepth},
            {"max_pages", maxPages},
            {"visited", nlohmann::json::array({result.Page.Url})},
            {"edges", nlohmann::json::array()},
        }.dump(2);
    }
}
