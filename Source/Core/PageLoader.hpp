#pragma once

#include "Core/Models.hpp"

#include <string_view>

namespace CodeBrowser::Core
{
    class PageLoader
    {
    public:
        explicit PageLoader(BrowserConfig config = {});
        [[nodiscard]] PageSnapshot Load(std::string_view url, Debug::NetworkLog& networkLog) const;

    private:
        [[nodiscard]] PageSnapshot LoadFile(std::string_view path, std::string_view originalUrl, Debug::NetworkLog& networkLog) const;
        [[nodiscard]] PageSnapshot LoadHttp(std::string_view url, Debug::NetworkLog& networkLog) const;
        [[nodiscard]] PageSnapshot LoadPlaceholder(std::string_view url, Debug::NetworkLog& networkLog) const;

        BrowserConfig _config;
    };
}
