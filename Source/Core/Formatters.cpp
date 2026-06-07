#include "Core/Formatters.hpp"

#include <sstream>

namespace
{
    void AppendNode(std::ostringstream& output, const CodeBrowser::Core::SemanticNode& node, std::string prefix, bool isLast)
    {
        output << prefix;
        if (!prefix.empty())
        {
            output << (isLast ? "`-- " : "|-- ");
        }

        output << CodeBrowser::Core::ToString(node.Role);
        if (!node.Name.empty())
        {
            output << ": " << node.Name;
        }
        output << '\n';

        const auto childPrefix = prefix + (prefix.empty() ? "" : (isLast ? "    " : "|   "));
        for (std::size_t index = 0; index < node.Children.size(); ++index)
        {
            AppendNode(output, node.Children[index], childPrefix, index + 1 == node.Children.size());
        }
    }
}

namespace CodeBrowser::Core
{
    std::string FormatMarkdown(const SemanticTree& tree)
    {
        auto output = std::ostringstream{};
        AppendNode(output, tree.Root, {}, true);
        return output.str();
    }

    std::string FormatTree(const SemanticTree& tree)
    {
        return FormatMarkdown(tree);
    }

    std::string FormatLlm(const SemanticTree& tree)
    {
        auto output = std::ostringstream{};
        output << "Total nodes: " << tree.Stats.TotalNodes << '\n';
        output << "Interactive nodes: " << tree.Stats.InteractiveNodes << '\n';
        output << "Links: " << tree.Stats.Links << "\n\n";
        output << FormatMarkdown(tree);
        return output.str();
    }
}
