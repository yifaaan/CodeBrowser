#pragma once

#include "Core/Browser.hpp"

#include <string>
#include <string_view>

namespace CodeBrowser::Kg
{
    class KnowledgeGraph
    {
    public:
        explicit KnowledgeGraph(const Core::Browser& browser);
        [[nodiscard]] std::string Crawl(std::string_view rootUrl, std::size_t maxDepth, std::size_t maxPages) const;

    private:
        const Core::Browser& _browser;
    };
}
