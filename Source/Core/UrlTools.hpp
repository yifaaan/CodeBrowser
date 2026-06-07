#pragma once

#include <string>
#include <string_view>

namespace CodeBrowser::Core
{
    [[nodiscard]] bool IsHttpUrl(std::string_view value);
    [[nodiscard]] bool IsExternalUrl(std::string_view value);
    [[nodiscard]] std::string NormalizeUrl(std::string_view value);
}
