#include "Core/Browser.hpp"

#include "Core/Formatters.hpp"
#include "Core/Json.hpp"
#include "Core/PageLoader.hpp"
#include "Core/SemanticExtractor.hpp"
#include "Core/UrlTools.hpp"

#include <nlohmann/json.hpp>
#include <utility>

namespace
{
    void CollectLinks(const CodeBrowser::Core::SemanticNode& node, CodeBrowser::Core::NavigationGraph& graph)
    {
        if (node.Role == CodeBrowser::Core::SemanticRole::Link && node.Href)
        {
            graph.Links.push_back({
                .Text = node.Name,
                .Url = *node.Href,
                .External = CodeBrowser::Core::IsExternalUrl(*node.Href),
            });
        }

        for (const auto& child : node.Children)
        {
            CollectLinks(child, graph);
        }
    }
}

namespace CodeBrowser::Core
{
    Browser::Browser() = default;

    Browser::Browser(BrowserConfig config)
        : _config(std::move(config))
    {
    }

    std::string Browser::GetVersion() const
    {
        return "0.1.0";
    }

    NavigateResult Browser::Navigate(std::string_view url, bool interactiveOnly) const
    {
        auto result = NavigateResult{};
        auto loader = PageLoader{_config};
        result.Page = loader.Load(url, result.Network);
        result.Tree = SemanticExtractor{}.Extract(result.Page.Html, result.Page.Url, interactiveOnly);
        CollectLinks(result.Tree.Root, result.Navigation);
        return result;
    }

    std::string Browser::Render(const NavigateResult& result, OutputFormat format, bool withNavigationGraph, bool withNetworkLog) const
    {
        if (format == OutputFormat::Json)
        {
            auto json = nlohmann::json{
                {"page", nlohmann::json::parse(ToJson(result.Page))},
                {"semantic_tree", nlohmann::json::parse(ToJson(result.Tree))},
            };
            if (withNavigationGraph)
            {
                json["navigation_graph"] = nlohmann::json::parse(ToJson(result.Navigation));
            }
            if (withNetworkLog)
            {
                json["network_log"] = nlohmann::json::parse(ToJson(result.Network));
            }

            return json.dump(2);
        }

        if (format == OutputFormat::Tree)
        {
            return FormatTree(result.Tree);
        }
        if (format == OutputFormat::Llm)
        {
            return FormatLlm(result.Tree);
        }

        return FormatMarkdown(result.Tree);
    }

    std::vector<TabInfo> Browser::ListTabs() const
    {
        return {};
    }
}
