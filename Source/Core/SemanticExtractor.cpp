#include "Core/SemanticExtractor.hpp"

#include <algorithm>
#include <cctype>
#include <regex>
#include <utility>

namespace
{
    std::string StripTags(std::string value)
    {
        value = std::regex_replace(value, std::regex{"<[^>]+>"}, "");
        const auto first = std::ranges::find_if(value, [](unsigned char ch) {
            return !std::isspace(ch);
        });
        value.erase(value.begin(), first);
        while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back())))
        {
            value.pop_back();
        }

        return value;
    }

    std::string AttributeValue(const std::string& tag, std::string_view name)
    {
        const auto pattern = std::string{name} + R"(\s*=\s*["']([^"']*)["'])";
        const auto expression = std::regex{pattern, std::regex::icase};
        auto match = std::smatch{};
        if (!std::regex_search(tag, match, expression))
        {
            return {};
        }

        return match[1].str();
    }

    bool HasAttribute(const std::string& tag, std::string_view name)
    {
        const auto pattern = std::string{R"(\s)"} + std::string{name} + R"((\s|=|>))";
        return std::regex_search(tag, std::regex{pattern, std::regex::icase});
    }
}

namespace CodeBrowser::Core
{
    SemanticTree SemanticExtractor::Extract(std::string_view html, std::string_view, bool interactiveOnly) const
    {
        auto tree = SemanticTree{};
        tree.Root.Role = SemanticRole::Document;
        tree.Root.Tag = "document";
        tree.Root.Name = "Document";
        tree.Stats.TotalNodes = 1;

        const auto text = std::string{html};
        const auto elementRegex = std::regex{R"(<(h[1-6]|a|button|input)\b([^>]*)>(.*?)</\1>|<(input)\b([^>]*)/?>)", std::regex::icase};

        for (auto it = std::sregex_iterator{text.begin(), text.end(), elementRegex}; it != std::sregex_iterator{}; ++it)
        {
            const auto& match = *it;
            const auto tag = match[1].matched ? match[1].str() : match[4].str();
            const auto attrs = match[2].matched ? match[2].str() : match[5].str();
            const auto fullTag = "<" + tag + attrs + ">";
            auto node = SemanticNode{};
            node.Tag = tag;
            node.Name = StripTags(match[3].str());

            if (tag[0] == 'h' || tag[0] == 'H')
            {
                node.Role = SemanticRole::Heading;
            }
            else if (tag == "a" || tag == "A")
            {
                node.Role = SemanticRole::Link;
                node.Interactive = true;
                node.Href = AttributeValue(fullTag, "href");
                node.Action = "navigate";
                ++tree.Stats.Links;
            }
            else if (tag == "button" || tag == "BUTTON")
            {
                node.Role = SemanticRole::Button;
                node.Interactive = true;
                node.Action = "click";
            }
            else
            {
                auto inputType = AttributeValue(fullTag, "type");
                if (inputType.empty())
                {
                    inputType = "text";
                }

                node.InputType = inputType;
                node.Name = AttributeValue(fullTag, "aria-label");
                if (node.Name.empty())
                {
                    node.Name = AttributeValue(fullTag, "placeholder");
                }
                if (node.Name.empty())
                {
                    node.Name = AttributeValue(fullTag, "name");
                }

                node.Interactive = true;
                if (inputType == "checkbox")
                {
                    node.Role = SemanticRole::Checkbox;
                    node.Action = "toggle";
                    node.IsChecked = HasAttribute(fullTag, "checked");
                }
                else if (inputType == "radio")
                {
                    node.Role = SemanticRole::Radio;
                    node.Action = "toggle";
                }
                else if (inputType == "file")
                {
                    node.Role = SemanticRole::FileInput;
                    node.Action = "upload";
                }
                else if (inputType == "submit" || inputType == "button")
                {
                    node.Role = SemanticRole::Button;
                    node.Action = "click";
                }
                else
                {
                    node.Role = SemanticRole::TextBox;
                    node.Action = "fill";
                }
            }

            node.ElementId = AttributeValue(fullTag, "id");
            node.Selector = node.ElementId && !node.ElementId->empty() ? "#" + *node.ElementId : node.Tag;
            node.IsDisabled = HasAttribute(fullTag, "disabled");
            node.IsRequired = HasAttribute(fullTag, "required");
            node.IsReadonly = HasAttribute(fullTag, "readonly");

            ++tree.Stats.TotalNodes;
            if (node.Interactive)
            {
                ++tree.Stats.InteractiveNodes;
            }

            if (!interactiveOnly || node.Interactive)
            {
                tree.Root.Children.push_back(std::move(node));
            }
        }

        return tree;
    }
}
