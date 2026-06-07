#pragma once

#include "Core/Models.hpp"

#include <string_view>

namespace CodeBrowser::Core
{
    class SemanticExtractor
    {
    public:
        [[nodiscard]] SemanticTree Extract(std::string_view html, std::string_view baseUrl, bool interactiveOnly = false) const;
    };
}
