#pragma once

#include "Core/Models.hpp"

#include <string>

namespace CodeBrowser::Core
{
    [[nodiscard]] std::string FormatMarkdown(const SemanticTree& tree);
    [[nodiscard]] std::string FormatTree(const SemanticTree& tree);
    [[nodiscard]] std::string FormatLlm(const SemanticTree& tree);
}
