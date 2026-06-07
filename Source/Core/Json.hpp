#pragma once

#include "Core/Models.hpp"

#include <string>

namespace CodeBrowser::Core
{
    [[nodiscard]] std::string ToJson(const SemanticTree& tree);
    [[nodiscard]] std::string ToJson(const PageSnapshot& page);
    [[nodiscard]] std::string ToJson(const NavigationGraph& graph);
    [[nodiscard]] std::string ToJson(const Debug::NetworkLog& log);
}
