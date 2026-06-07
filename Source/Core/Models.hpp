#pragma once

#include "Debug/NetworkLog.hpp"

#include <cstdint>
#include <nlohmann/json_fwd.hpp>
#include <optional>
#include <string>
#include <vector>

namespace CodeBrowser::Core
{
    enum class SemanticRole
    {
        Document,
        Heading,
        Link,
        Button,
        TextBox,
        Checkbox,
        Radio,
        FileInput,
        Generic
    };

    enum class OutputFormat
    {
        Markdown,
        Tree,
        Json,
        Llm
    };

    struct SelectOption
    {
        std::string Text;
        std::string Value;
        bool Selected = false;
    };

    struct SemanticNode
    {
        SemanticRole Role = SemanticRole::Generic;
        std::string Tag;
        std::string Name;
        bool Interactive = false;
        std::vector<SemanticNode> Children;
        std::optional<bool> IsDisabled;
        std::optional<std::string> Href;
        std::optional<std::string> Action;
        std::optional<std::string> ElementId;
        std::optional<std::string> Selector;
        std::optional<std::string> InputType;
        std::optional<std::string> Placeholder;
        std::optional<bool> IsRequired;
        std::optional<bool> IsReadonly;
        std::optional<std::string> CurrentValue;
        std::optional<bool> IsChecked;
        std::vector<SelectOption> Options;
    };

    struct TreeStats
    {
        std::size_t TotalNodes = 0;
        std::size_t InteractiveNodes = 0;
        std::size_t Links = 0;
        std::size_t Forms = 0;
    };

    struct SemanticTree
    {
        SemanticNode Root;
        TreeStats Stats;
    };

    struct NavigationLink
    {
        std::string Text;
        std::string Url;
        bool External = false;
    };

    struct NavigationGraph
    {
        std::vector<NavigationLink> Links;
    };

    struct PageSnapshot
    {
        std::string Url;
        std::uint16_t Status = 200;
        std::string ContentType = "text/html";
        std::string Title;
        std::string Html;
    };

    struct BrowserConfig
    {
        std::string UserAgent = "CodeBrowser/0.1.0";
        std::uint32_t TimeoutMs = 10000;
    };

    struct TabInfo
    {
        std::string Id;
        std::string Url;
        std::string Title;
    };

    struct NavigateResult
    {
        PageSnapshot Page;
        SemanticTree Tree;
        NavigationGraph Navigation;
        Debug::NetworkLog Network;
    };

    [[nodiscard]] const char* ToString(SemanticRole role) noexcept;
    [[nodiscard]] bool IsLandmark(SemanticRole role) noexcept;

    void to_json(nlohmann::json& json, const SelectOption& option);
    void from_json(const nlohmann::json& json, SelectOption& option);
    void to_json(nlohmann::json& json, const SemanticNode& node);
    void from_json(const nlohmann::json& json, SemanticNode& node);
    void to_json(nlohmann::json& json, const TreeStats& stats);
    void from_json(const nlohmann::json& json, TreeStats& stats);
    void to_json(nlohmann::json& json, const SemanticTree& tree);
    void from_json(const nlohmann::json& json, SemanticTree& tree);
    void to_json(nlohmann::json& json, const NavigationLink& link);
    void from_json(const nlohmann::json& json, NavigationLink& link);
    void to_json(nlohmann::json& json, const NavigationGraph& graph);
    void from_json(const nlohmann::json& json, NavigationGraph& graph);
    void to_json(nlohmann::json& json, const PageSnapshot& page);
    void from_json(const nlohmann::json& json, PageSnapshot& page);
    void to_json(nlohmann::json& json, const BrowserConfig& config);
    void from_json(const nlohmann::json& json, BrowserConfig& config);
    void to_json(nlohmann::json& json, const TabInfo& tab);
    void from_json(const nlohmann::json& json, TabInfo& tab);
    void to_json(nlohmann::json& json, const NavigateResult& result);
    void from_json(const nlohmann::json& json, NavigateResult& result);
}
