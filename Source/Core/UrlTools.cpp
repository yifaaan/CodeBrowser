#include "Core/UrlTools.hpp"

#include <algorithm>

namespace CodeBrowser::Core
{
    bool IsHttpUrl(std::string_view value)
    {
        return value.starts_with("http://") || value.starts_with("https://");
    }

    bool IsExternalUrl(std::string_view value)
    {
        return IsHttpUrl(value);
    }

    std::string NormalizeUrl(std::string_view value)
    {
        auto result = std::string{value};
        result.erase(result.begin(), std::ranges::find_if(result, [](unsigned char ch) {
            return ch > ' ';
        }));
        while (!result.empty() && static_cast<unsigned char>(result.back()) <= ' ')
        {
            result.pop_back();
        }

        return result;
    }
}
