#include "Core/Json.hpp"

#include <nlohmann/json.hpp>

namespace CodeBrowser::Core
{
    std::string ToJson(const SemanticTree& tree)
    {
        auto json = nlohmann::json{};
        to_json(json, tree);
        return json.dump(2);
    }

    std::string ToJson(const PageSnapshot& page)
    {
        auto json = nlohmann::json{};
        to_json(json, page);
        return json.dump(2);
    }

    std::string ToJson(const NavigationGraph& graph)
    {
        auto json = nlohmann::json{};
        to_json(json, graph);
        return json.dump(2);
    }

    std::string ToJson(const Debug::NetworkLog& log)
    {
        auto json = nlohmann::json{};
        CodeBrowser::Debug::to_json(json, log);
        return json.dump(2);
    }
}
