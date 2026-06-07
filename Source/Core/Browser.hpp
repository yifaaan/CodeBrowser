#pragma once

#include "Core/Models.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace CodeBrowser::Core
{
    class Browser
    {
    public:
        Browser();
        explicit Browser(BrowserConfig config);

        [[nodiscard]] std::string GetVersion() const;
        [[nodiscard]] NavigateResult Navigate(std::string_view url, bool interactiveOnly = false) const;
        [[nodiscard]] std::string Render(const NavigateResult& result, OutputFormat format, bool withNavigationGraph, bool withNetworkLog) const;
        [[nodiscard]] std::vector<TabInfo> ListTabs() const;

    private:
        BrowserConfig _config;
    };
}
