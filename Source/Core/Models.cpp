#include "Core/Models.hpp"

#include <nlohmann/json.hpp>

namespace CodeBrowser::Core
{
    const char* ToString(SemanticRole role) noexcept
    {
        switch (role)
        {
        case SemanticRole::Document:
            return "document";
        case SemanticRole::Heading:
            return "heading";
        case SemanticRole::Link:
            return "link";
        case SemanticRole::Button:
            return "button";
        case SemanticRole::TextBox:
            return "textbox";
        case SemanticRole::Checkbox:
            return "checkbox";
        case SemanticRole::Radio:
            return "radio";
        case SemanticRole::FileInput:
            return "file_input";
        case SemanticRole::Generic:
            return "generic";
        }

        return "generic";
    }

    bool IsLandmark(SemanticRole role) noexcept
    {
        return role == SemanticRole::Document;
    }

    void to_json(nlohmann::json& json, const SelectOption& option)
    {
        json = {{"text", option.Text}, {"value", option.Value}, {"selected", option.Selected}};
    }

    void from_json(const nlohmann::json& json, SelectOption& option)
    {
        option.Text = json.value("text", std::string{});
        option.Value = json.value("value", std::string{});
        option.Selected = json.value("selected", false);
    }

    void to_json(nlohmann::json& json, const SemanticNode& node)
    {
        json = {
            {"role", ToString(node.Role)},
            {"tag", node.Tag},
            {"interactive", node.Interactive},
            {"children", node.Children},
        };

        if (!node.Name.empty())
            json["name"] = node.Name;
        if (node.IsDisabled)
            json["is_disabled"] = *node.IsDisabled;
        if (node.Href)
            json["href"] = *node.Href;
        if (node.Action)
            json["action"] = *node.Action;
        if (node.ElementId)
            json["element_id"] = *node.ElementId;
        if (node.Selector)
            json["selector"] = *node.Selector;
        if (node.InputType)
            json["input_type"] = *node.InputType;
        if (node.Placeholder)
            json["placeholder"] = *node.Placeholder;
        if (node.IsRequired)
            json["is_required"] = *node.IsRequired;
        if (node.IsReadonly)
            json["is_readonly"] = *node.IsReadonly;
        if (node.CurrentValue)
            json["current_value"] = *node.CurrentValue;
        if (node.IsChecked)
            json["is_checked"] = *node.IsChecked;
        if (!node.Options.empty())
            json["options"] = node.Options;
    }

    void from_json(const nlohmann::json& json, SemanticNode& node)
    {
        const auto role = json.value("role", std::string{"generic"});
        if (role == "document")
            node.Role = SemanticRole::Document;
        else if (role == "heading")
            node.Role = SemanticRole::Heading;
        else if (role == "link")
            node.Role = SemanticRole::Link;
        else if (role == "button")
            node.Role = SemanticRole::Button;
        else if (role == "textbox")
            node.Role = SemanticRole::TextBox;
        else if (role == "checkbox")
            node.Role = SemanticRole::Checkbox;
        else if (role == "radio")
            node.Role = SemanticRole::Radio;
        else if (role == "file_input")
            node.Role = SemanticRole::FileInput;
        else
            node.Role = SemanticRole::Generic;

        node.Tag = json.value("tag", std::string{});
        node.Name = json.value("name", std::string{});
        node.Interactive = json.value("interactive", false);
        node.Children = json.value("children", std::vector<SemanticNode>{});
        if (json.contains("is_disabled"))
            node.IsDisabled = json.at("is_disabled").get<bool>();
        if (json.contains("href"))
            node.Href = json.at("href").get<std::string>();
        if (json.contains("action"))
            node.Action = json.at("action").get<std::string>();
        if (json.contains("element_id"))
            node.ElementId = json.at("element_id").get<std::string>();
        if (json.contains("selector"))
            node.Selector = json.at("selector").get<std::string>();
        if (json.contains("input_type"))
            node.InputType = json.at("input_type").get<std::string>();
        if (json.contains("placeholder"))
            node.Placeholder = json.at("placeholder").get<std::string>();
        if (json.contains("is_required"))
            node.IsRequired = json.at("is_required").get<bool>();
        if (json.contains("is_readonly"))
            node.IsReadonly = json.at("is_readonly").get<bool>();
        if (json.contains("current_value"))
            node.CurrentValue = json.at("current_value").get<std::string>();
        if (json.contains("is_checked"))
            node.IsChecked = json.at("is_checked").get<bool>();
        node.Options = json.value("options", std::vector<SelectOption>{});
    }

    void to_json(nlohmann::json& json, const TreeStats& stats)
    {
        json = {
            {"total_nodes", stats.TotalNodes},
            {"interactive_nodes", stats.InteractiveNodes},
            {"links", stats.Links},
            {"forms", stats.Forms},
        };
    }

    void from_json(const nlohmann::json& json, TreeStats& stats)
    {
        stats.TotalNodes = json.value("total_nodes", std::size_t{0});
        stats.InteractiveNodes = json.value("interactive_nodes", std::size_t{0});
        stats.Links = json.value("links", std::size_t{0});
        stats.Forms = json.value("forms", std::size_t{0});
    }

    void to_json(nlohmann::json& json, const SemanticTree& tree)
    {
        json = {{"root", tree.Root}, {"stats", tree.Stats}};
    }

    void from_json(const nlohmann::json& json, SemanticTree& tree)
    {
        tree.Root = json.value("root", SemanticNode{});
        tree.Stats = json.value("stats", TreeStats{});
    }

    void to_json(nlohmann::json& json, const NavigationLink& link)
    {
        json = {{"text", link.Text}, {"url", link.Url}, {"external", link.External}};
    }

    void from_json(const nlohmann::json& json, NavigationLink& link)
    {
        link.Text = json.value("text", std::string{});
        link.Url = json.value("url", std::string{});
        link.External = json.value("external", false);
    }

    void to_json(nlohmann::json& json, const NavigationGraph& graph)
    {
        json = {{"links", graph.Links}};
    }

    void from_json(const nlohmann::json& json, NavigationGraph& graph)
    {
        graph.Links = json.value("links", std::vector<NavigationLink>{});
    }

    void to_json(nlohmann::json& json, const PageSnapshot& page)
    {
        json = {
            {"url", page.Url},
            {"status", page.Status},
            {"content_type", page.ContentType},
            {"title", page.Title},
        };
    }

    void from_json(const nlohmann::json& json, PageSnapshot& page)
    {
        page.Url = json.value("url", std::string{});
        page.Status = json.value("status", std::uint16_t{200});
        page.ContentType = json.value("content_type", std::string{"text/html"});
        page.Title = json.value("title", std::string{});
        page.Html = json.value("html", std::string{});
    }

    void to_json(nlohmann::json& json, const BrowserConfig& config)
    {
        json = {{"user_agent", config.UserAgent}, {"timeout_ms", config.TimeoutMs}};
    }

    void from_json(const nlohmann::json& json, BrowserConfig& config)
    {
        config.UserAgent = json.value("user_agent", std::string{"CodeBrowser/0.1.0"});
        config.TimeoutMs = json.value("timeout_ms", std::uint32_t{10000});
    }

    void to_json(nlohmann::json& json, const TabInfo& tab)
    {
        json = {{"id", tab.Id}, {"url", tab.Url}, {"title", tab.Title}};
    }

    void from_json(const nlohmann::json& json, TabInfo& tab)
    {
        tab.Id = json.value("id", std::string{});
        tab.Url = json.value("url", std::string{});
        tab.Title = json.value("title", std::string{});
    }

    void to_json(nlohmann::json& json, const NavigateResult& result)
    {
        json = {
            {"page", result.Page},
            {"semantic_tree", result.Tree},
            {"navigation_graph", result.Navigation},
            {"network_log", result.Network},
        };
    }

    void from_json(const nlohmann::json& json, NavigateResult& result)
    {
        result.Page = json.value("page", PageSnapshot{});
        result.Tree = json.value("semantic_tree", SemanticTree{});
        result.Navigation = json.value("navigation_graph", NavigationGraph{});
        result.Network = json.value("network_log", Debug::NetworkLog{});
    }
}
